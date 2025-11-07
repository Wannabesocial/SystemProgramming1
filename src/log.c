#include "log.h"

#include <stdio.h>
#include <stdlib.h>

void log_init_Logfile(const char *logfile_path){

    FILE *logfile = fopen(logfile_path , "w");
    if(logfile == NULL){
        perror("fopen in (log_init_ManagerLogfile)");
        exit(EXIT_FAILURE);
    }

    fclose(logfile);
}

void log_write_Logfile(const char *logfile_path, const char *message){

    FILE *logfile = fopen(logfile_path, "a");
    if(logfile == NULL){
        perror("fopen in (log_write_ManagerLogfile)");
        exit(EXIT_FAILURE);
    }

    fprintf(logfile, "%s\n", message);

    fclose(logfile);
}



