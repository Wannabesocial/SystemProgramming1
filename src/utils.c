#include <time.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <stdio.h>
#include <stdlib.h>
#include <dirent.h>
#include <string.h>
#include <errno.h>
#include <stdbool.h>

#include "utils.h"
#include "link_list.h"
#include "queue.h"
#include "sync_info.h"
#include "ipc.h"
#include "worker_info.h"


void ut_get_time(char *sync_time){

    time_t current_time = time(NULL);

    struct tm *tmp = localtime(&current_time);

    strftime(sync_time, syin_time_SIZE, "%Y-%m-%d %H:%M:%S", tmp);

}

_config_info *ut_read_config(int *size, const char *config_path){

    //Open file with a specific format
    FILE *config_file = fopen(config_path, "r");
    if(config_file == NULL){
        perror("Error in (ut_read_confige)");
        exit(EXIT_FAILURE);
    }

    char buff[syin_dir_SIZE];
    int rows = 0;
    
    //Count the tottal rows
    while(fscanf(config_file, "%s %s", buff, buff) == 2)
        rows++;

    _config_info *config_array = malloc(sizeof(_config_info) * rows);
    if(config_array == NULL){
        perror("Error in (ut_read_config)");
        fclose(config_file);
        exit(EXIT_FAILURE);
    }

    //go and save the <source> <target>
    fseek(config_file, 0, SEEK_SET); //reset reading from start
    for(int i = 0; i < rows; i++){
        fscanf(config_file, "%s %s", config_array[i].source_dir, config_array[i].target_dir);
    }

    fclose(config_file);

    *size = rows;
    return config_array;
}

void ut_create_worker(_q_info *q_info, const _link_list *list, _worker_info *WInfo_array, int max_workers){

    char buff[4]; //to save the operation
    sprintf(buff, "%d", q_info->operation);

    //Save the LINK LIST node in the infos
    int free_potition = winfo_FindFree_worker(WInfo_array, max_workers);

    _ll_node *ll_node = ll_exist_source_dir(list, q_info->source_dir);
    if(ll_node == NULL){
        perror("Something goes WORNG (ut_create_worker)");
        exit(EXIT_FAILURE);
    }

    WInfo_array[free_potition].ll_node = ll_node;
    WInfo_array[free_potition].is_console = q_info->is_console;

    pid_t pid;
    pid = fork();

    switch(pid){

        //Something goes wrong
        case -1:
            perror("FORK ERROR");
            exit(EXIT_FAILURE);

        //Child must execute the Worker
        case 0:
            winfo_close_fds(WInfo_array, max_workers, free_potition); //close all the useless for me FDs

            //we DUP the WRITE_END_PIPE-->STDOUT
            if(dup2(WInfo_array[free_potition].fd[ipc_WRITE_END], STDOUT_FILENO) == -1){
                perror("DUP2 in (ut_create_worker)");
                exit(EXIT_FAILURE);
            }

            execlp(WORKER_EXE, WORKER_EXE, q_info->source_dir, q_info->targer_dir, q_info->filename, buff, NULL);

            //If we go here something very bad happend
            perror("EXEC FAILED");
            exit(EXIT_FAILURE);

        //Father save the PID in the INFOS
        default:
            WInfo_array[free_potition].pid = pid;


            //winfo_Print(WInfo_array, max_workers);//TESTTTTTTTTTTTT 
    }

}

void ut_sync_config(_link_list *list, _queue *queue, const char *config_path, int i_fd){

    _q_info q_info;

    int size;
    _config_info *config_array = ut_read_config(&size, config_path); //read the config

    int wd;

    //For the config files
    for(int i = 0; i < size; i++){

        //add to watch
        wd = inotify_add_watch(i_fd, config_array[i].source_dir, MY_INO_FLAGS);
        if(wd == -1){
            perror("Error in (inotify_add_watch)");
            continue;
        }

        //we skip the already existed dir
        if(ll_exist_source_dir(list, config_array[i].source_dir) != NULL)
            continue;

        //we add all the jobs in the queue and in the History (sync_info_mem)
        ll_insert(list, config_array[i].source_dir, config_array[i].target_dir, wd);
        q_insert(queue, config_array[i].source_dir, config_array[i].target_dir, ALL, FULL, false); //ALL-FULL becouse we sync the config     
    }

    free(config_array);
}

void ut_shedule_pending_jobs(_queue *queue, int max_workers, int *current_workers, const _link_list *list, _worker_info *WInfo_array){

    _q_info q_info;

    while((*current_workers < max_workers) && (!q_is_empty(queue))){

        (*current_workers)++;

        q_pop(queue, &q_info);
        ut_create_worker(&q_info, list, WInfo_array, max_workers);
    }
}

bool ut_file_exist(const char *dir_name, const char *filename){

    //Try open dir
    DIR *dir = opendir(dir_name);
    if(dir == NULL){
        perror("Error in (file_exist)");
        exit(EXIT_FAILURE);
    }

    bool found = false;
    struct dirent *dir_info;

    //Try find the file
    while((dir_info = readdir(dir)) != NULL){

        if(strcmp(dir_info->d_name, filename) == 0){
            found = true;
            break;
        }
    }

    closedir(dir);
    return found;
}

void ut_triger_inotify(_link_list *list, _queue *queue, int i_fd){

    char buff[INOT_READ_SIZE];
    ssize_t lenn;
    struct inotify_event *event;

    _operation operation;
    _ll_node *ll_node;

    lenn = read(i_fd, buff, INOT_READ_SIZE);
    if(lenn == -1){
    //if((lenn == -1) && (errno != EINTR)){
        perror("read in (ut_triger_inotify)");
        exit(EXIT_FAILURE);
    }

    //Read throught all the events and save these in the Queue
    for(char *ptr = buff; ptr < buff + lenn; ptr += sizeof(struct inotify_event) + event->len){

        event = (struct inotify_event *)ptr;

        //If we remove from INOTFY ignore the ivent
        if(event->mask & IN_IGNORED) continue;

        ll_node = ll_exist_wd(list, event->wd);

        //We must find if is CREATE or MODIFIED operation
        if(event->mask & IN_CLOSE_WRITE){
            operation = (ut_file_exist(ll_node->sync_info.target_dir, event->name)) ? MODIFIED : ADDED;
        }
        else{
            operation = DELETED;
        }
        
        q_insert(queue, ll_node->sync_info.source_dir, ll_node->sync_info.target_dir, event->name, operation, false);
    }
}

bool ut_handle_worker_termination(const int worker_fd, _worker_info *WInfo_array, const int max_workers, int *current_workers, char *log_buff, char *to_console_msg){
    
    //Read the worker report
    char buff[ipc_MAX_MESSAGE];
    ipc_Safe_READ(worker_fd, buff);    

    _worker_report *report = ut_decode_report(buff); //Decode the message
    
    //Update the list via the Workers Info
    int p = winfo_find_worker(WInfo_array, max_workers, report->pid);
    ll_fill_remain(WInfo_array[p].ll_node, report->result, report->time_snap, report->errors);

    _sync_info *sync_info = &(WInfo_array[p].ll_node->sync_info);

    //Print the EXEC report in terminal
    ut_print_worker_report(report);

    //Create the message that will print to MANAGER LOGFILE
    ut_manipulate_report(sync_info, report, log_buff);

    //Save the source of the instruction and if is console save the msg to buffer
    bool is_console = WInfo_array[p].is_console;
    if(is_console) sprintf(to_console_msg, "[%s] Sync completed %s -> %s Errors:%d", report->time_snap,
        sync_info->source_dir, sync_info->target_dir, sync_info->error_count);

    //Reset the Workers Info values for the ended worker
    winfo_reset_worker(report->pid, WInfo_array, max_workers);

    //Wait the Child to end
    (*current_workers)--;
    if(waitpid(report->pid, NULL, 0) == -1){
        perror("waitpid in (ut_handle_worker_termination)");
        exit(EXIT_FAILURE);
    }    

    free(report->details);
    free(report);

    return is_console;
}

_worker_report *ut_decode_report(char *report){

    _worker_report *worker_report = (_worker_report *)malloc(sizeof(_worker_report));
    if(worker_report == NULL){
        perror("malloc in (ut_decode_report)");
        exit(EXIT_FAILURE);
    }

    char delimeter[] = {ipc_NEW_MESSAGE_INFO, '\0'}, tmp[ipc_MAX_MESSAGE];
    strcpy(tmp, report);

    char *token = strtok(tmp, delimeter);

    for(int i = 0; token != NULL; i++, token = strtok(NULL, delimeter)){

        switch(i){

            case TIMESNAP:
                strcpy(worker_report->time_snap, token);
                break;
            
            case PID:
                worker_report->pid = (pid_t)atoi(token);
                break;
            
            case OPERATION:
                worker_report->operation = atoi(token);
                break;
            
            case RESULT:
                worker_report->result = atoi(token);
                break;
            
            case ERRORS:
                worker_report->errors = atoi(token);
                break;

            case COPIED:
                worker_report->copied = atoi(token);
                break;

            case SKIPPED:
                worker_report->skipped = atoi(token);
                break;

            case DETAILS:
                worker_report->details = (char *)malloc(strlen(token) + 1);
                if(worker_report->details == NULL){
                    perror("malloc in (ut_decode_report)");
                    exit(EXIT_FAILURE);
                }

                strcpy(worker_report->details, token);
                break;
            
            default:
                perror("SomeThing goes very wrong in(ut_decode_report)");
                exit(EXIT_FAILURE);
        }
    }

    return worker_report;
}

int ut_max_FD(const _worker_info *WInfo_array, const int size, const int i_fd, const int ffs_in){

    int max = ffs_in;

    if(i_fd > max){
        max = i_fd;
    }

    for(int i = 0; i < size; i++){

        if(WInfo_array[i].fd[ipc_READ_END] > max){
            max = WInfo_array[i].fd[ipc_READ_END];
        }
    }

    return max;
}

void ut_print_worker_report(const _worker_report *worker_report){

    printf("\nEXEC_REPORT_START\n");
    printf("[%s] [%s] [Errors:%d]\n", str_operation[worker_report->operation], str_result[worker_report->result], worker_report->errors);

    if(worker_report->operation == FULL) printf("%d files copied, %d files skipped\n", worker_report->copied, worker_report->skipped);

    if(strcmp(worker_report->details, SKIP) != 0) printf("%s",worker_report->details);

    printf("EXEC_REPORT_END\n");
}

void ut_manipulate_report(const _sync_info *sync_info, const _worker_report *worker_report, char *buff){

    char standard[ipc_MAX_MESSAGE];

    //Default message
    sprintf(standard, "[%s] [%s] [%s] [%d] [%s] [%s]", worker_report->time_snap, sync_info->source_dir, sync_info->target_dir,
        worker_report->pid, str_operation[worker_report->operation], str_result[worker_report->result]);

    //We must add only [x files copid, y files skipped]
    if(worker_report->operation == FULL){
        sprintf(buff, "%s [%d files copied, %d skipped]", standard, worker_report->copied, worker_report->skipped);
        return;
    }

    //In the ather cases we have only one detail message and we must remove the '\n'
    worker_report->details[strlen(worker_report->details) - 1] = '\0';

    sprintf(buff, "%s [%s]", standard, worker_report->details);

}

