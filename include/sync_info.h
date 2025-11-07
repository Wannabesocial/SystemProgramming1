#ifndef SYNC_INFO_H
#define SYNC_INFO_H

#include <stdbool.h>

#define syin_dir_SIZE 128 //sync info Buffers size
#define syin_time_SIZE 20 //date Buffer Size .Format "Year-Month-Date Hours:Minutes:Seconts" (20 = 2*5 + 4(year) + 1(space) + 4(--,::) + 1('\0')) 
#define syin_empty_time "-"
#define syin_no_error_yet 0

#define NO_ACTIVE -1

/* Convert _status to string with information ,int-->string */
static const char *const str_result[] = {"SUCCESS", "ERROR", "PARTIAL", "NONE"};

/* Convert active wd-->string */
#define STR_ACTIVE(wd) (((wd) == -1) ? "NO" : "YES")

typedef enum {SUCCESS, ERROR, PARTIAL, NONE} _result;
/* Success : all files success
Error : all files fail
Partial : some files succes(at least one),and some fail(at least one)
NONE: not action yet (init value) */


struct _sync_info{
    char source_dir[syin_dir_SIZE];
    char target_dir[syin_dir_SIZE];
    _result result; //what happend in the last sync
    char last_sync_time[syin_time_SIZE];
    int wd; //see if the target file is watched by INOTIFY or it will be soon (+ if is wathed i know the wd)
    int error_count; //count the total files that could not sync (for w/e reason)
};

typedef struct _sync_info _sync_info;

#endif
