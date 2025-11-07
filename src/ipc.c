#include "ipc.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>

#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>

#include <errno.h>

void ipc_Safe_READ(const int fd, char *buff){

    size_t tottal_bytes, readed_bytes = 0;
    ssize_t len;

    //Read the length of the message
    len = read(fd, &tottal_bytes, sizeof(size_t));
    if(len != sizeof(size_t)){
        perror("read(1) in (ipc_Safe_READ)");
        exit(EXIT_FAILURE);
    }

    //Read the message
    while(readed_bytes < tottal_bytes){

        if((len = read(fd, buff + readed_bytes, tottal_bytes - readed_bytes)) == -1){
            perror("read(2) in (ipc_Safe_READ)");
            exit(EXIT_FAILURE);
        }
        readed_bytes += (size_t)len;
    }

    //Do not forget the '\0'
    buff[tottal_bytes] = '\0';
}

void ipc_Safe_WRITE(const int fd,const char *buff){

    size_t tottal_bytes = strlen(buff), writed_bytes = 0;
    ssize_t len;

    //Write the length of the message
    if(write(fd, &tottal_bytes, sizeof(size_t)) == -1){
        perror("write(1) in (ipc_Safe_WRITE)");
        exit(EXIT_FAILURE);
    }

    //Write the message
    while(writed_bytes < tottal_bytes){

        if((len = write(fd, buff + writed_bytes, tottal_bytes - writed_bytes)) == -1){
            perror("write(2) in (cm_Safe_WRITE)");
            exit(EXIT_FAILURE);
        }
        writed_bytes += (size_t)len;
    }
}

void ipc_create_FIFOs(const char* FIFOs_name){

    mkfifo(FIFOs_name, 0600);
    int result;

    switch(errno){

        //All went good
        case 0:
            break;

        //File already exist
        case EEXIST:
            if(unlink(FIFOs_name) == -1){
                perror("unlink in (ipc_create_FIFOs)"); //Something goes wrong
                exit(EXIT_FAILURE);
            }
            if(mkfifo(FIFOs_name, 0600) == -1){
                perror("mkfifo in (ipc_create_FIFOs)"); //Create new FIFOs
                exit(EXIT_FAILURE);
            }

            break;
        
        //Ather problem
        default:
            perror("FIRST mkfifo in (ipc_create_FIFOs)");
            exit(EXIT_FAILURE);
    }
}

int ipc_open_FIFOs(const char *FIFOs_name, int flags){

    int fd = open(FIFOs_name, flags);
    if(fd == -1){
        perror("open in (ipc_open_FIFOs)");
        exit(EXIT_FAILURE);
    }

    return fd;
}

void ipc_delete_FIFOs(const char *FIFOs_name){

    if(unlink(FIFOs_name) == -1){
        perror("unlick in (ipc_delete_FIFOs)");
        exit(EXIT_FAILURE);
    }

}
