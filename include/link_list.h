#ifndef LINK_LIST_H
#define LINK_LIST_H

#include "sync_info.h"

typedef struct _ll_node _ll_node; //link list node

struct _ll_node{
    _sync_info sync_info;
    _ll_node *next;
};

typedef struct _link_list _link_list;

struct _link_list{
    _ll_node *start; //O(1) pop , pop from start
    _ll_node *end; //O(1) insert
    int count; //number of nodes in link list
};




/* --------------------------------------------------------- */

/* Initialize the link list */
void ll_init(_link_list *root);

/* See if the link list is empty or not */
bool ll_is_empty(_link_list *root);

/* Print the link list */
void ll_print(_link_list root);

/* Insert. The insert it is done only from the end.
Outofill the active to TRUE, and fill the athers with init values.
If the source dit already in link list then we do not add it */
void ll_insert(_link_list *root, const char *source_dir,const char *target_dir, int wd); 

/* Go and find if a source_dir exist or not. If yes save the NODE else return NULL */
_ll_node  *ll_exist_source_dir(const _link_list *root, const char *source_dir);

/* Go and find the NODE witch has a specific wd. If does not exist return NULL */
_ll_node *ll_exist_wd(_link_list *root, int wd);

/* Fill the remaining 'empty' space. */
void ll_fill_remain(_ll_node *ll_node, _result result, char *last_sync_time, int error_count);

/* Go find the node with the source_dir and update the wd (usefull if we stop or add to watch) */
void ll_update_wd(_link_list *root, const char *source_dir, int new_wd);

/* Pop from the start of the link list */
void ll_pop(_link_list *root);

/* Go pop all the time until the link list is empty */
void ll_delete(_link_list *root);

#endif
