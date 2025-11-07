#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <unistd.h>

#include "ipc.h"
#include "q_info.h"
#include "utils.h"
#include "modifier.h"

#define SOURCE_DIR_PATH 1
#define TARGET_DIR_PATH 2
#define FILENAME 3
#define OPERATION_Pot 4

int main(int argc, char **argv){

    if(argc != 5){
        perror("./worker <source dir path> <target dir path> <filename> <operation>\n");
        return 1;
    }

    _operation operation = atoi(argv[OPERATION_Pot]);
    
    char source_file_path[syin_dir_SIZE], target_file_path[syin_dir_SIZE];

    sprintf(source_file_path, "%s/%s", argv[SOURCE_DIR_PATH], argv[FILENAME]);
    sprintf(target_file_path, "%s/%s", argv[TARGET_DIR_PATH], argv[FILENAME]);

    char error_details[ipc_MAX_MESSAGE];
    error_details[0] = '\0';

    /* Unique errors is olnly the unlink errors in the FULL operation.We add them in the tottal number only and in the details */
    int tottal_errors = 0, max_errors = 0, unique_errors = 0, copied_files = 0, skipped_files = 0;

    //Actions base on operation we get.We ensure from Manager that all is valid operations
    switch(operation){

        /* Do a full sync
        1)delete every existed file in target dir
        2)create the new files 
        3)copy-paste files from sourcedir->targer_dir */
        case FULL:
            unique_errors = mod_clear_dir(argv[TARGET_DIR_PATH], error_details);
            tottal_errors = mod_Full_sync(argv[SOURCE_DIR_PATH], argv[TARGET_DIR_PATH], error_details, &max_errors);

            copied_files = max_errors - tottal_errors;
            skipped_files = tottal_errors;
            break;

        /* Do add
        1)create a new file
        2)copy-paste everything even if nothing exist from source->target */
        case ADDED:
            max_errors = 1; //Working with only one file
            tottal_errors = mod_copy_files(source_file_path, target_file_path, argv[FILENAME], error_details);
            break;
        
        /* Do modify
        1)truncate the already existed file
        2)copy-paste everything from source->target */
        case MODIFIED:
            max_errors = 1; //Working with only one file
            tottal_errors = mod_copy_files(source_file_path, target_file_path, argv[FILENAME], error_details);
            break;
        
        /* Do delete
        1)delete the file */
        case DELETED:
            if(unlink(target_file_path) == -1){
                mod_handle_error_IO(error_details, argv[FILENAME], mod_UNLINK_ERROR, "trg");
                tottal_errors = 1;
                max_errors = 1;
            }
            break;
        
        default:
            perror("Something goes very bad");
            return 1;
    }    

    int tottal_unique_errors = tottal_errors + unique_errors;

    _result result;
    //Decide what the result is
    if(tottal_unique_errors == 0){ //no errors
        result = SUCCESS;
    }
    else if(tottal_unique_errors >= max_errors){ //Max posible errors
        result = ERROR;
    }
    else{ //at least on error and one succes file
        result = PARTIAL;
    }

    //If have SUCCESS error_details is empty
    if(operation != FULL && result == SUCCESS){
        sprintf(error_details, "FILE: %s\n", argv[FILENAME]);
    }

    if(strlen(error_details) == 0){
        strcat(error_details,SKIP);
    }

    char buff[ipc_MAX_MESSAGE + 100];
    char time[syin_time_SIZE];
    ut_get_time(time);

    pid_t pid = getpid();

    sprintf(buff, "%s\t%d\t%d\t%d\t%d\t%d\t%d\t%s", time, pid, operation, result, tottal_unique_errors, copied_files, skipped_files, error_details);
    ipc_Safe_WRITE(STDOUT_FILENO, buff);
    
    return 0;
}