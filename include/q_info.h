#ifndef Q_INFO_H
#define Q_INFO_H

#include "sync_info.h"

#define filename_Size 32
#define ALL "ALL"

typedef struct _q_info _q_info;

static char *str_operation[] = {"FULL", "ADDED", "MODIFIED", "DELETED"};

typedef enum {FULL, ADDED, MODIFIED, DELETED} _operation;

struct _q_info{
    char source_dir[syin_dir_SIZE];
    char targer_dir[syin_dir_SIZE];
    char filename[filename_Size];
    _operation operation;
    bool is_console;
};

#endif