#include "modifier.h"
#include "sync_info.h"

#include <dirent.h>
#include <sys/types.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>

int mod_handle_error_IO(char *details, const char *filename, int error_type, const char *from){

    char buff[128], *str = strerror(errno);
    // sprintf(buff, "FILE (%s) %s: %s - %s\n", from, filename, str_error_type[error_type], str);
    sprintf(buff, "FILE %s: %s\n", filename, str);
    strcat(details, buff);
    return 1;
}

int mod_copy_files(const char *source_file_path, const char *target_file_path, const char* filename, char *details){

    char *str;
    char buff[ipc_MAX_MESSAGE];
    int source_fd, target_fd;

    //Open source file
    if((source_fd = open(source_file_path, O_RDONLY)) == -1){
        return mod_handle_error_IO(details, filename, mod_OPEN_ERROR, "src"); //Save the error message
    }
   
    //Open target file, if does not exist create it 
    if((target_fd = open(target_file_path, O_TRUNC | O_WRONLY | O_CREAT, 0644)) == -1){
        close(source_fd);
        return mod_handle_error_IO(details, filename, mod_OPEN_ERROR, "trg"); //Save the error message
    }

    ssize_t read_bytes, write_bytes;
    size_t len;
    //We do a safe read-from-source, write-to-target
    while((read_bytes = read(source_fd, buff, ipc_MAX_MESSAGE)) != 0){

        if(read_bytes == -1){
            close(target_fd); close(source_fd);
            return mod_handle_error_IO(details, filename, mod_READ_ERROR, "src"); //Save the error message
        }

        //Safe write
        write_bytes = 0;
        while(write_bytes < read_bytes){

            if((len = write(target_fd, buff + write_bytes, read_bytes - write_bytes)) == -1){
                close(target_fd); close(source_fd);
                return mod_handle_error_IO(details, filename, mod_WRITE_ERROR, "trg"); //Save the error message
            }

            write_bytes += (ssize_t)len;
        }
    }

    close(source_fd); close(target_fd);
    return 0;
}

int mod_Full_sync(const char *source_dir_path, const char *target_dir_path, char *details, int *max_errors){

    DIR *dir;
    struct dirent *direntp;

    char target_file_path[syin_dir_SIZE * 2 + 10]; //target_file_path = target_dir_path + '/' + filename
    char source_file_path[syin_dir_SIZE * 2 + 10]; //source_file_path = source_dir_path + '/' + filename
    int errors = 0; //Error counter

    //Open the directory
    if((dir = opendir(source_dir_path)) == NULL){
        perror("opendir(1) in (mod_Full_sync)");
        exit(EXIT_FAILURE);
    }

    //Iterate thru the source directory count the number of files (max possible errors).And copy it
    while((direntp = readdir(dir)) != NULL){

        //Skip the current directory . and the parent directory ..
        if(strcmp(direntp->d_name, ".") == 0 || strcmp(direntp->d_name, "..") == 0){
            continue;
        }

        (*max_errors)++;
        sprintf(target_file_path, "%s/%s", target_dir_path, direntp->d_name);
        sprintf(source_file_path, "%s/%s", source_dir_path, direntp->d_name);
        errors += mod_copy_files(source_file_path, target_file_path, direntp->d_name, details);
    }    

    closedir(dir);
    return errors;
}

int mod_clear_dir(const char *dir_path, char *details){

    DIR *dirp;
    struct dirent *direntp;

    int errors = 0; //Error counter
    char buff[ipc_MAX_MESSAGE];

    //Open directory
    if((dirp = opendir(dir_path)) == NULL){
        perror("opendir in (mod_clear_dir)");
        exit(EXIT_FAILURE);
    }

    //Iterate over the directory, delete the files and count the errors
    while((direntp = readdir(dirp)) != NULL){

        //Skip the current directory . and the parent directory ..
        if(strcmp(direntp->d_name, ".") == 0 || strcmp(direntp->d_name, "..") == 0){
            continue;
        }

        //Remove the file
        sprintf(buff, "%s/%s", dir_path, direntp->d_name);
        if(unlink(buff) == -1){
            errors += mod_handle_error_IO(details, direntp->d_name, mod_UNLINK_ERROR, "trg");            
        }
    }

    closedir(dirp);
    return errors;
}

