#include "log.h"
#include "ipc.h"
#include "sync_info.h"
#include "console.h"
#include "utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <string.h>

#define LOGFILE 1

int main(int argc, char **argv){

    if(argc != 2){
        printf("./ffs_manager <console-logfile>\n");
        return 1;
    }

    log_init_Logfile(argv[LOGFILE]);

    _console_operation console_operation;
    bool SHUTDOWN = false, valid = false;

    int manager_response;
    int ffs_in = ipc_open_FIFOs(ipc_FFS_IN, O_WRONLY);
    int ffs_out = ipc_open_FIFOs(ipc_FFS_OUT, O_RDWR);

    char operation[co_OPERATION_SIZE], source_dir[syin_dir_SIZE], target_dir[syin_dir_SIZE], user_input[2 * syin_dir_SIZE];
    char to_manager_msg[2 * syin_dir_SIZE + 50], from_manager_msg[ipc_MAX_MESSAGE], time[syin_time_SIZE], buff[2 * syin_dir_SIZE + 50];

    while(!SHUTDOWN){

        //Read user input until is a valid one
        valid = false;
        while(!valid){

            printf(">");
            fgets(user_input, sizeof(user_input), stdin);
            valid = co_valid_input(user_input, operation, source_dir, target_dir);
        }
    
        //Write to MANAGER and save to History
        ut_get_time(time);

        console_operation = co_find_console_operation(operation);
        switch(console_operation){

            case add:
                sprintf(to_manager_msg, "%s\t%s\t%s", operation, source_dir, target_dir);
                sprintf(buff, "[%s] Command %s %s -> %s", time, operation, source_dir, target_dir);
                break;
            
            case shutdown:
                sprintf(to_manager_msg, "%s", operation);
                sprintf(buff, "[%s] Command %s", time, operation);
                break;
            
            default:
                sprintf(to_manager_msg, "%s\t%s", operation, source_dir);
                sprintf(buff, "[%s] Commnad %s %s", time, operation, source_dir);
        }

        log_write_Logfile(argv[LOGFILE], buff); //save to History

        ipc_Safe_WRITE(ffs_in, to_manager_msg);  //write to manager    

        //Read manager answer. Base on operation we do more number of reads
        co_handel_manager_msg(ffs_out, argv[LOGFILE], from_manager_msg); //defoult

        switch(console_operation){

            case syncr:
                co_handel_manager_msg(ffs_out, argv[LOGFILE], from_manager_msg);
                break;
            
            case shutdown:
                co_handel_manager_msg(ffs_out, argv[LOGFILE], from_manager_msg);
                co_handel_manager_msg(ffs_out, argv[LOGFILE], from_manager_msg);

                SHUTDOWN = true;
                break;
        }
    }    

    close(ffs_out); close(ffs_in);
    return 0;
}