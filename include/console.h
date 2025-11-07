#ifndef CONSOLE_H
#define CONSOLE_H

#include <stdbool.h>

#include "link_list.h"
#include "queue.h"
#include "worker_info.h"

#define co_OPERATION_SIZE 16

#define co_ALL_CONSOLE_OPERATION 5

typedef enum {add, cancel, status, syncr, shutdown, error_console_operation} _console_operation;

static const char *str_console_operation[] = {"add", "cancel", "status", "sync", "shutdown"};

//---------------------------------------------------------

/* Take the input and see if it is valid or not. Save the commands */
bool co_valid_input(char *user_input, char *operation, char *source_dir, char *target_dir);

/* Read manager message, right to console logfile and in terminal  */
void co_handel_manager_msg(const int ffs_out, const char *console_logfile, char *msg);

//---------------------------------------------------------

/* Decode console message */
void co_decode_console(char *console_message, char *operation, char *source_dir, char *target_dir);

/* Manager do actions based on the operation from console */
void co_handle_console_msg(const int ffs_in, const int ffs_out,bool *SHUTDOWN, _link_list *list, _queue *queue, _worker_info *WInfo_array, const int max_workers, const int i_fd, const char *logfile);

/* Find the operation base on a string. Convert string --> int */
_console_operation co_find_console_operation(const char *operation);

/* Try to find if a worker is syncing a given directory */
int winfo_is_syncing(const _worker_info *WInfo_array, const int max_worker, const char *source_dir);

#endif