#ifndef QUEUE_H
#define QUEUE_H

#include "q_info.h"

/* Same logic with link_list.h */

typedef struct _q_node _q_node;

struct _q_node{
    _q_info q_info;
    _q_node *next;
};

typedef struct _queue _queue;

struct _queue{
    _q_node *start;
    _q_node *end;
    int count;
};

/* -------------------------------------------- */

/* Initialize the Queue */
void q_init(_queue *queue);

/* Print the Queue */
void q_print(_queue queue);

/* Check if Queue is empty */
bool q_is_empty(_queue *queue);

/* Insert to Queue. From end */
void q_insert(_queue *queue, const char *source_dir, const char *target_dir, const char *filename, const _operation operation, const bool is_console);

/* Pop from Queue. From start. Fill the q_info and alocate memmory */
void q_pop(_queue *queue, _q_info *q_info);

/* Delete the Queue */
void q_delete(_queue *queue);

#endif