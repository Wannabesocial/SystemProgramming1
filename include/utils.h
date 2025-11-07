#ifndef UTILS_H
#define UTILS_H

#include "worker_info.h"
#include "sync_info.h"
#include "link_list.h"
#include "queue.h"
#include "q_info.h"

#include <stdbool.h>
#include <sys/inotify.h>

#define MY_INO_FLAGS (IN_CLOSE_WRITE | IN_DELETE)

/* Temporary place */
#define INOT_READ_SIZE (20 * (sizeof(struct inotify_event) + 16)) //average of MAX 20 events in one read



#define WORKER_EXE "./worker"

typedef struct _config_info _config_info;

struct _config_info{
    char source_dir[syin_dir_SIZE];
    char target_dir[syin_dir_SIZE];
};


/* ------------------------------------------------------ */

/* Get the cuurent time in a readable way */
void ut_get_time(char *sync_time);

/* Read all the config in a array. You must free it after you end using it */
_config_info *ut_read_config(int *size, const char *config_path);

/* Create the workers */
void ut_create_worker(_q_info *q_info, const _link_list *list, _worker_info *WInfo_array, int max_workers);

/* Read config file save the data in the List and in the Queue */
void ut_sync_config(_link_list *list, _queue *queue,const char *config_path, int i_fd);

/* As long as we have free workers or we have Jobs in the Queue give them job (by respecting both free worker and Queue) */
void ut_shedule_pending_jobs(_queue *queue, int max_workers, int *current_workers, const _link_list *list, _worker_info *WInfos_array);

/* See if a file in a dir exist or not. Important so we know if we have operation MODIFIED or CREATE */
bool ut_file_exist(const char *dir_name, const char *filename);

/* Read Inotify events and add these in the Queue */
void ut_triger_inotify(_link_list *list, _queue *queue, const int i_fd);

/* Handle the termination of the Worker. Return the message that will go into LOGFILE. Return the source of the instruction is CONSOLE or not */
bool ut_handle_worker_termination(const int worker_fd, _worker_info *WInfo_array, const int max_workers, int *current_workers, char *log_buff, char *to_console_msg);

/* Take the report and Decode so the message are usefull */
_worker_report *ut_decode_report(char *report);

/* FInd the max FD number */
int ut_max_FD(const _worker_info *WInfo_array, const int size, const int i_fd, const int ffs_in);

/* Print the EXEC report */
void ut_print_worker_report(const _worker_report *worker_report);

/* Mnipulate console and manager log message after a worker end */
void ut_manipulate_report(const _sync_info *sync_info, const _worker_report *worker_report, char *buff);

#endif