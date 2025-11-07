#ifndef MODIFIER_H
#define MODIFIER_H

#include "q_info.h"
#include "ipc.h"

#define mod_READ_ERROR 0
#define mod_WRITE_ERROR 1
#define mod_OPEN_ERROR 2
#define mod_UNLINK_ERROR 3

static const char *str_error_type[] = {"Read error", "Write error", "Open error", "Unlink error"};



/*  1)If target does not exist create it.
    2)If target exist truncate it.
    3)Take 2 files and ensure you do a good copy-paste from source->target file. Save the details (errors).Return if a error was found or not */
int mod_copy_files(const char *source_file_path, const char *target_file_path, const char* filename, char *details);

/* Handle the error from low lvl I/O, aka save it */
int mod_handle_error_IO(char *details, const char *filename, int error_type, const char *from);

/* Create new files and copy-paste everything */
int mod_Full_sync(const char *source_dir_path, const char *target_dir_path, char *details, int *max_errors);

/* Fully clear (delete) all files in a give directory */
int mod_clear_dir(const char *dir_path, char *details);


#endif