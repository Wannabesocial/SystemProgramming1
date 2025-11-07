#include "worker_info.h"
#include "ipc.h"

#include <stdio.h>
#include <sys/select.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

_worker_info *winfo_Init(int max_workers){

    _worker_info *workers_info_array = (_worker_info *)malloc(sizeof(_worker_info) * max_workers);
    if(workers_info_array == NULL){
        perror("malloc in (cm_WorkersInfo_Init)");
        exit(EXIT_FAILURE);
    }

    //Initialize the values
    for(int i = 0; i < max_workers; i++){

        if(pipe(workers_info_array[i].fd) == -1){
            perror("pipe in cm_WorkersInfo_Init");
            exit(EXIT_FAILURE);
        }

        workers_info_array[i].ll_node = NULL;
        workers_info_array[i].pid = winfo_NOT_USED;
        workers_info_array[i].is_console = false;
    }

    return workers_info_array;
}

void winfo_Print(const _worker_info *WInfo_array , int max_workers){

    printf("\n");
    printf("WORKERS INFO\n");

    for(int i = 0; i < max_workers; i++){

        printf("[READ:%d, WRITE:%d PID:%d Is Console:%s SOURCE DIR:",WInfo_array[i].fd[ipc_READ_END], WInfo_array[i].fd[ipc_READ_END],
            WInfo_array[i].pid, is_CONSOLE(WInfo_array[i].is_console));

        if(WInfo_array[i].ll_node == NULL)
            printf("NONE]\n");
        else
            printf("%s]\n",WInfo_array[i].ll_node->sync_info.source_dir);
    }

    printf("\n");
}

int winfo_FindFree_worker(const _worker_info *WInfo_array, int max_workers){

    int p = -1;

    for(int i = 0; i < max_workers; i++){

        if(WInfo_array[i].pid == winfo_NOT_USED){
            p = i;
            break;
        }
    }
    return p;
}

void winfo_close_fds(_worker_info *WInfo_array, int max_workers, int free_potition){

    //Close everything exept for my WRITE END from FD pipe
    for(int i = 0; i < max_workers; i++){

        //CLose only READ END
        if(i == free_potition){
            if(close(WInfo_array[i].fd[ipc_READ_END]) == -1){
                perror("close1 in (winfo_close_fds)");
                exit(EXIT_FAILURE);
            }
            continue;
        }

        if(close(WInfo_array[i].fd[ipc_READ_END]) == -1 || close(WInfo_array[i].fd[ipc_WRITE_END]) == -1){
            perror("close2 in (winfo_close_fds)");
            exit(EXIT_FAILURE);
        }
    }
}

void winfo_reset_worker(const pid_t pid, _worker_info *WInfo_array, const int max_workers){

    int p;

    //Find the WORKER that end
    for(int i = 0; i < max_workers; i++){

        if(WInfo_array[i].pid == pid){
            p = i;
            break;
        }
    }

    //Reset to Initialize values
    WInfo_array[p].pid = winfo_NOT_USED;
    WInfo_array[p].ll_node = NULL;
    WInfo_array[p].is_console = false;
}

void winfo_Set_Select(const _worker_info *WInfo_array, const int max_workers, fd_set *rfds){

    FD_ZERO(rfds); //Set with zeros 

    //Add our FDs for active workers
    for(int i = 0; i < max_workers; i++){
        FD_SET(WInfo_array[i].fd[ipc_READ_END], rfds);
    }
}

int winfo_find_worker(const _worker_info *WInfo_array, const int max_workers, const pid_t pid){

    int p = 0;
    for(int i = 0; i < max_workers; i++){

        if(WInfo_array[i].pid == pid){
            p = i;
            break;
        }
    }
    return p;
}

int winfo_is_syncing(const _worker_info *WInfo_array, const int max_worker, const char *source_dir){

    int syncing_potition = -1; 

    for(int i = 0; i < max_worker; i++){

        //if worker does not even working skip it
        if(WInfo_array[i].ll_node == NULL) continue;
        
        if(strcmp(WInfo_array[i].ll_node->sync_info.source_dir, source_dir) == 0){
            syncing_potition = i;
            break;
        }
    }

    return syncing_potition;
}

