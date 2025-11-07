#include "console.h"
#include "string.h"
#include "log.h"
#include "ipc.h"
#include "utils.h"
#include "sync_info.h"

#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

bool co_valid_input(char *user_input, char *operation, char *source_dir, char *target_dir){

    user_input[strlen(user_input) - 1] = '\0'; //remove the '\n'

    bool valid = false;
    int commands = 0;

    char delimeter[2] = " ";
    char *token = strtok(user_input, delimeter);

    //No input given
    if(token == NULL){
        return valid;
    }

    //See the number of commands
    while(token != NULL){

        commands++;

        switch(commands){
            case 1:
                strcpy(operation, token); //save the operation
                break;

            case 2:
                strcpy(source_dir, token); //save the source directory
                break;
            
            case 3:
                strcpy(target_dir, token); //save the target directory
                break;
            
            default:
                printf("To many arguments\n");
        }

        token = strtok(NULL, delimeter);
    }

    //See if the command exist (add, sync, etc) and if the tottal number of commands much
    _console_operation console_operation = co_find_console_operation(operation);

    switch(console_operation){

        case add:
            if(commands == 3) valid = true;
            break;
        
        case shutdown:
            if(commands == 1) valid = true;
            break;

        case error_console_operation:
            break;

        default:
            if(commands == 2) valid = true;   
    }
    
    return valid;
}

_console_operation co_find_console_operation(const char *operation){

    _console_operation command;

    for(command = 0; command < co_ALL_CONSOLE_OPERATION; command++)
        if(strcmp(operation, str_console_operation[command]) == 0)
            break;
    
    return command;
}

void co_handel_manager_msg(const int ffs_out, const char *console_logfile, char *msg){

    ipc_Safe_READ(ffs_out, msg);
    log_write_Logfile(console_logfile, msg);  
    printf("%s\n", msg);
}

void co_decode_console(char *console_message, char *operation, char *source_dir, char *target_dir){

    char delimeter[2] = "\t";
    char *token = strtok(console_message, delimeter);

    int x = 0;
    while(token != NULL){

        switch(x){

            case 0:
                strcpy(operation, token);
                break;
            
            case 1:
                strcpy(source_dir, token);
                break;
            
            case 2:
                strcpy(target_dir, token);
                break;
        }

        token = strtok(NULL, delimeter);
        x++;
    }
}

void co_handle_console_msg(const int ffs_in, const int ffs_out, bool *SHUTDOWN, _link_list *list, _queue *queue, _worker_info *WInfo_array, const int max_workers, const int i_fd, const char *logfile){

    char operation[co_OPERATION_SIZE], source_dir[syin_dir_SIZE] = ".", target_dir[syin_dir_SIZE] = ".";
    char from_console_msg[2 * syin_dir_SIZE], logfile_msg[2 * syin_dir_SIZE + 2 * syin_time_SIZE + 20];

    bool success = false; //Result of the operations that console ask manager

    int wd, syncing_potition;
    _ll_node *ll_node;

    //Read the message from the console
    ipc_Safe_READ(ffs_in, from_console_msg);

    //Decode message so we can procces it
    co_decode_console(from_console_msg, operation, source_dir, target_dir);

    char to_console_msg[ipc_MAX_MESSAGE/2], time[syin_time_SIZE];

    ut_get_time(time);

    _console_operation console_operation = co_find_console_operation(operation);

    if(console_operation != shutdown) ll_node = ll_exist_source_dir(list, source_dir);

    //In case we must do (cancel , status, sync) but user give us a wrong directory
    if(console_operation != shutdown && console_operation != add && ll_node == NULL){
        sprintf(to_console_msg, "[%s] False dictionary for commands (cancel, status, sync)", time);
        printf("\n%s\n", to_console_msg);
        ipc_Safe_WRITE(ffs_out, to_console_msg);
        return;
    }

    switch(console_operation){

        case add:

            wd = inotify_add_watch(i_fd, source_dir, MY_INO_FLAGS);
            if(wd == -1){
                perror("inotify_add_watch in (co_handle_console_msg)");
                exit(EXIT_FAILURE);
            }

            if(ll_node != NULL){ //exist in link list
                sprintf(to_console_msg, "[%s] Already in queue: %s", time, source_dir);

                //Exist but is not active.So we activate it and we start a FULL sync
                if(ll_node->sync_info.wd == NO_ACTIVE){ 
                    //wd = inotify_add_watch(i_fd, source_dir, MY_INO_FLAGS);
                    q_insert(queue, source_dir, target_dir, ALL, FULL, false); //add to queue for full (false couse is add not sync)
                    ll_node->sync_info.wd = wd; //update wd
                    //ll_update_wd(list, source_dir, wd);
                }

                break;
            }

            //wd = inotify_add_watch(i_fd, source_dir, MY_INO_FLAGS); //add to INOTIFY
            q_insert(queue, source_dir, target_dir, ALL, FULL, false); //add to queue for full (false couse is add not sync)
            ll_insert(list, source_dir, target_dir, wd); //add to sync_mem_info
            sprintf(to_console_msg, "[%s] Added directory: %s -> %s\n[%s] Monitoring started for %s", time, source_dir, target_dir, time, source_dir);
            break;
        
        case cancel:

            if(ll_node->sync_info.wd == NO_ACTIVE){ //it is not active
                sprintf(to_console_msg, "[%s] Directory not monitored: %s", time, source_dir);
                break;
            }

            if(inotify_rm_watch(i_fd, ll_node->sync_info.wd) == -1){ //remove from INOTIFY
                perror("inotify_rm_watch in (co_handle_console_msg)");
                exit(EXIT_FAILURE);
            }

            ll_node->sync_info.wd = NO_ACTIVE; //update the link list

            //write it on manager logfile (usefull for bash)
            sprintf(logfile_msg, "[%s] [%s] [%s] [-] [CANCEL] [-] [-]", time, source_dir, ll_node->sync_info.target_dir); 
            log_write_Logfile(logfile, logfile_msg);

            sprintf(to_console_msg, "[%s] Monitoring stopped for %s", time, source_dir);
            break;
        
        case shutdown:
            sprintf(to_console_msg, "[%s] Shutting down manager...\n[%s] Waiting remaining queued tasks.", time, time);
            *SHUTDOWN = true;
            break;

        case status:
        
            if(ll_node->sync_info.wd == NO_ACTIVE){ //it is not active
                sprintf(to_console_msg, "[%s] Directory not monitored: %s", time, source_dir);
                break;
            }

            sprintf(to_console_msg, "[%s] Status requested for %s\nDirectory:%s\nTarget:%s\nLast Sync:%s\nErrors: %d\nStatus: Active",
            time, source_dir, source_dir, ll_node->sync_info.target_dir, ll_node->sync_info.last_sync_time, ll_node->sync_info.error_count);
            break;
        
        case syncr:

            if((syncing_potition = winfo_is_syncing(WInfo_array, max_workers, source_dir)) != -1){ //Already someone is working NOW
                
                WInfo_array[syncing_potition].is_console = true; //go in the worker potiton amd change the source (false->true) so later we sent the result in the console
                sprintf(to_console_msg, "[%s] Sync already in progress %s", time, source_dir);
                break;
            }

            //Add it for SYNC operation (true couse we want after it end to return result to console)
            q_insert(queue, source_dir, ll_node->sync_info.target_dir, ALL, FULL, true);

            sprintf(to_console_msg, "[%s] Syncing directory: %s -> %s", time, source_dir, ll_node->sync_info.target_dir);
            break;
    }

    printf("\n%s\n", to_console_msg);
    ipc_Safe_WRITE(ffs_out, to_console_msg);
}

