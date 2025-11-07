#include "ipc.h"
#include "worker_info.h"
#include "link_list.h"
#include "queue.h"
#include "utils.h"
#include "log.h"


#include "console.h"


#include <sys/types.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>

#define LOGFILE 1
#define CONFIGE 2
#define WORKERS 3

int main(int argc , char **argv){
    
    int max_workers, current_workers = 0;

    switch(argc){
        case 3:
            max_workers = 5; //Defoult max workers
            break;

        case 4:
            max_workers = atoi(argv[WORKERS]); //What user give us
            break;

        default:
            printf("./ffs_manager <logfile> <config> <worker limit>\n");
            return 1;
    }
 
    log_init_Logfile(argv[LOGFILE]);

    ipc_create_FIFOs(ipc_FFS_IN);
    ipc_create_FIFOs(ipc_FFS_OUT);

    int ffs_in = ipc_open_FIFOs(ipc_FFS_IN, ipc_FFS_IN_FLAGS);
    int ffs_out = ipc_open_FIFOs(ipc_FFS_OUT, ipc_FFS_OUT_FLAGS);
    
    _link_list list;
    _queue queue;
    _worker_info *WInfo_array = winfo_Init(max_workers);

    ll_init(&list);
    q_init(&queue);

    int i_fd = inotify_init();    

    ut_sync_config(&list, &queue, argv[CONFIGE], i_fd);
    ut_shedule_pending_jobs(&queue, max_workers, &current_workers, &list, WInfo_array);

    bool SHUTDOWN = false, is_console;
    bool flag = true; //Flag is for the third message that manager must sent to console
    
    char manager_log_buff[ipc_MAX_MESSAGE], time[syin_time_SIZE];;
    char from_console_msg[2 * syin_dir_SIZE + 50], to_console_msg[ipc_MAX_MESSAGE/2];
    
    int max_fd = ut_max_FD(WInfo_array, max_workers, i_fd, ffs_in);

    fd_set rfds;
    
    while(!SHUTDOWN || (current_workers != 0) || (!q_is_empty(&queue))){

        //Initialize the read set
        winfo_Set_Select(WInfo_array, max_workers, &rfds);    

        if(!SHUTDOWN){ /* If get shupdown, stop wait for (INOTIFY and CONSOLE) */
            FD_SET(i_fd, &rfds);
            FD_SET(ffs_in, &rfds);
        }

        //We stay blocked until we reseave a message from (console, inotify, or workers)
        if(select(max_fd + 1, &rfds, NULL, NULL, NULL) == -1){
            perror("select in (main)");
            exit(EXIT_FAILURE);
        }

        //Console message
        if(FD_ISSET(ffs_in, &rfds)){
            co_handle_console_msg(ffs_in, ffs_out, &SHUTDOWN, &list, &queue, WInfo_array, max_workers, i_fd, argv[LOGFILE]);
        }

        //Inotify message
        if(FD_ISSET(i_fd, &rfds)){
            ut_triger_inotify(&list, &queue, i_fd);
        }

        //Workers message
        for(int i = 0; i < max_workers; i++){

            if(FD_ISSET(WInfo_array[i].fd[ipc_READ_END], &rfds)){

                is_console = ut_handle_worker_termination(WInfo_array[i].fd[ipc_READ_END], WInfo_array, max_workers, &current_workers, manager_log_buff, to_console_msg);
                
                log_write_Logfile(argv[LOGFILE], manager_log_buff); //Report to MANAGER LOGFILE

                //If come from CONSOLE report to CONSOLE
                if(is_console){
                    printf("%s\n", to_console_msg);
                    ipc_Safe_WRITE(ffs_out, to_console_msg);
                }
            }
        }

        ut_shedule_pending_jobs(&queue, max_workers, &current_workers, &list, WInfo_array); //Try to shedule jobs if possible
    
        //We sent the secont message to console
        if(flag == true && SHUTDOWN && q_is_empty(&queue)){
            flag = false;
            ut_get_time(time);
            sprintf(to_console_msg, "[%s] Waiting for all active workers to finish.", time);
            printf("\n%s\n", to_console_msg);
            ipc_Safe_WRITE(ffs_out, to_console_msg);
        }
    }

    //Dealocate the memmory
    ll_delete(&list);
    q_delete(&queue);
    free(WInfo_array);

    //Console can terminate now
    ut_get_time(time);
    sprintf(to_console_msg, "[%s] Manager shutdown complete.", time);
    printf("\n%s\n", to_console_msg);
    ipc_Safe_WRITE(ffs_out, to_console_msg);  

    //Clear the FIFOs
    ipc_delete_FIFOs(ipc_FFS_IN);
    ipc_delete_FIFOs(ipc_FFS_OUT);

    //close the FIFOs
    close(ffs_in); close(ffs_out);
    return 0;
}