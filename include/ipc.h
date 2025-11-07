#ifndef IPC_H
#define IPC_H

#include <fcntl.h>

#define ipc_READ_END 0
#define ipc_WRITE_END 1 

#define ipc_MAX_MESSAGE 2048
#define ipc_NEW_MESSAGE_INFO '\t'

#define ipc_FFS_IN "tools/fss_in" //CONSOLE-write, MANAGER-read
#define ipc_FFS_OUT "tools/fss_out" //CONSOLE-read, MANAGER-write

#define SKIP "SKIP"

/*  1)Becouse manager creates and open FIFOs, we do not want him to wait so we use (O_NONBLOCK)
    2)Because of (1) we must open FFS_OUT in both Read and Write so we do not get a error.Even if we will never use it for Read */
#define ipc_FFS_IN_FLAGS (O_RDONLY | O_NONBLOCK)
#define ipc_FFS_OUT_FLAGS (O_RDWR | O_NONBLOCK)

/* ----------------------------------------------------------------- */

/* Safe READ via PIPEs */
void ipc_Safe_READ(const int fd, char *buff);

/* Safe WRITE via PIPEs */
void ipc_Safe_WRITE(const int fd,const char *buff);

/* If old FIFOs exist delete it, Create 2 FIFOs for communication bettwen MANAGER-CONSOLE */
void ipc_create_FIFOs(const char* FIFOs_name);

/* Open FIFOs with the specific flags.And return the file descriptor */
int ipc_open_FIFOs(const char *FIFOs_name, int flags);

/* Delete FIFOs */
void ipc_delete_FIFOs(const char *FIFOs_name);

#endif