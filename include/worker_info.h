#ifndef WORKER_INFO_H
#define WORKER_INFO_H

#include "q_info.h"
#include "link_list.h"
#include <sys/types.h>
#include <sys/select.h>

#define is_CONSOLE(x) (((x) == true) ? "YES" : "NO")

/* Here we will try to MAP the Worker_ID to the LINK LIST node witch has take the job */
struct _worker_info{
    int fd[2]; //file descriptor (read,write) end
    pid_t pid; //so we know what process working (or if none works)
    
    bool is_console; //Is the command from console?

    /*so we can have instant access and we can
    1) easily modify the new values from worker (status, snapsot, errors )
    2) we can take half the data we need for report in .log (<source>, <target>) */
    _ll_node *ll_node;
};

typedef struct _worker_info _worker_info;


struct _worker_report{
    char time_snap[syin_time_SIZE];
    pid_t pid;
    _operation operation;
    _result result;
    int copied;
    int skipped;
    int errors;
    char *details;
};

typedef struct _worker_report _worker_report;

#define TIMESNAP 0
#define PID 1
#define OPERATION 2
#define RESULT 3 
#define ERRORS 4
#define COPIED 5
#define SKIPPED 6
#define DETAILS 7 

#define winfo_NOT_USED -1 

/* ------------------------------------------------------------ */

/* Initialize the STRUCT that has the WorkerInfo. We have exactly max_workers entries. Every worker has its one info */
_worker_info *winfo_Init(int max_workers);

/* Print the Worker Infos */
void winfo_Print(const _worker_info *WInfo_array, int max_workers);

/* Find, and return the first potition in Worker Info Array. We are sure that exist at least one */
int winfo_FindFree_worker(const _worker_info *WInfo_array, int max_workers);

/* Close all the file descriptor for the Worker.c exepct for your potition in the WorkInfo Array and DUP2 the STDOUT */
void winfo_close_fds(_worker_info *WInfo_array, int max_workers, int free_potition);

/* After a WORKER end.Find his potition and Init her values */
void winfo_reset_worker(const pid_t pid, _worker_info *WInfo_array, const int max_workers);

/* Init the SET for the SELECT and add our IMPORTANT FDs (the read one that has a active worker) from Workers Info */
void winfo_Set_Select(const _worker_info *WInfo_array, const int max_workers, fd_set *rfds);

/* Return the potition of a specific worker base on PID */
int winfo_find_worker(const _worker_info *WInfo_array, const int max_worker, const pid_t pid);

/* Find if a worker is syncing a given directory. And return the potition (if not exist -1) */
int winfo_is_syncing(const _worker_info *WInfo_array, const int max_worker, const char *source_dir);

#endif