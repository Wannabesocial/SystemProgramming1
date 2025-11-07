#ifndef LOG_H
#define LOG_H

/* If file do not exist Create it. If exist truncate. */
void log_init_Logfile(const char *logfile_path);

/* Write message in the Manager LogFile */
void log_write_Logfile(const char *logfile_path, const char *message);

#endif