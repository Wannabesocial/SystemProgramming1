#include "queue.h"
#include "worker_info.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>



void q_init(_queue *queue){

    queue->start = NULL;
    queue->end = NULL;
    queue->count = 0;

}

void q_print(_queue queue){

    printf("\nQueue size is %d \n",queue.count);

    _q_node *q_node = queue.start;
    //Traverse through the Queue
    while(q_node != NULL){
        printf("[Source:(%s) Target:(%s) Filename:(%s) Operation:(%s) Is Console:(%s)]\n",
            q_node->q_info.source_dir,q_node->q_info.targer_dir,
            q_node->q_info.filename,str_operation[q_node->q_info.operation],
            is_CONSOLE(q_node->q_info.is_console));

        q_node = q_node->next;
    }

}

bool q_is_empty(_queue *queue){

    return (queue->count == 0) ? true : false;

}

void q_insert(_queue *queue, const char *source_dir, const char *target_dir, const char *filename, const _operation operation, const bool is_console){

    _q_node *new_node = (_q_node *)malloc(sizeof(_q_node));
    if(new_node == NULL){
        perror("Error in (q_insert)");
        exit(EXIT_FAILURE);
    }

    //Transfer all the data
    strcpy(new_node->q_info.source_dir, source_dir);
    strcpy(new_node->q_info.targer_dir, target_dir);
    strcpy(new_node->q_info.filename, filename);
    new_node->q_info.operation = operation;
    new_node->q_info.is_console = is_console;

    //Insert it at the end
    new_node->next = NULL;

    if(q_is_empty(queue))
        queue->start = new_node;
    else
        queue->end->next = new_node;
    
    queue->end = new_node;
    queue->count++;

}

void q_pop(_queue *queue, _q_info *q_info){
    
    //Transfer the data
    _q_node *temp = queue->start;
    
    if(q_info != NULL){
        strcpy(q_info->source_dir, temp->q_info.source_dir);
        strcpy(q_info->targer_dir, temp->q_info.targer_dir);
        strcpy(q_info->filename, temp->q_info.filename);
        q_info->operation = temp->q_info.operation;
        q_info->is_console = temp->q_info.is_console;
    }

    //Pop the start and free
    queue->start = queue->start->next;
    queue->count--;

    free(temp);

}

void q_delete(_queue *queue){

    //Pop untill is empty
    while(q_is_empty(queue) == false)
        q_pop(queue, NULL);

}
