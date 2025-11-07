#include "link_list.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>


void ll_init(_link_list *list){

    list->count = 0;
    list->start = NULL;
    list->end = NULL;

}

bool ll_is_empty(_link_list *list){

    return (list->count == 0) ? true : false;

}

void ll_print(_link_list list){

    printf("\nList size = %d\n",list.count);

    _ll_node *ll_node = list.start; 
    
    while(ll_node != NULL){
        printf("[Source:(%s)\t Trget:(%s)\t Active:%s\t Wd:%d\t Status:%s\t Last Sync:(%s)\t Errors:%d]\n",
            ll_node->sync_info.source_dir, ll_node->sync_info.target_dir,
            STR_ACTIVE(ll_node->sync_info.wd), ll_node->sync_info.wd,
            str_result[ll_node->sync_info.result], ll_node->sync_info.last_sync_time,
            ll_node->sync_info.error_count);

        ll_node = ll_node->next;
    }

}

void ll_insert(_link_list *list, const char *source_dir,const char *target_dir, int wd){

    //Chech to see if the source dir already exist
    _ll_node *node = ll_exist_source_dir(list, source_dir);
    if(node != NULL){
        printf("\nINSERT DENIED [%s has target]\n",source_dir);
        return;
    }

    _ll_node *new_node = (_ll_node *)malloc(sizeof(_ll_node));
    if(new_node == NULL){
        perror("Error in (ll_insert)");
        exit(EXIT_FAILURE);
    }

    //fill the Trash values
    new_node->sync_info.result = NONE;
    strcpy(new_node->sync_info.last_sync_time,syin_empty_time);
    new_node->sync_info.error_count = syin_no_error_yet;

    //transfer the data
    new_node->sync_info.wd = wd;
    strcpy(new_node->sync_info.source_dir,source_dir);
    strcpy(new_node->sync_info.target_dir,target_dir);

    //we go to the end so next node is NULL
    new_node->next = NULL;
    
    //if we are the 1st element both start and end look on us
    if(ll_is_empty(list))
        list->start = new_node;
    else
        list->end->next = new_node;

    list->end = new_node;
    list->count++;
}

_ll_node *ll_exist_source_dir(const _link_list *list, const char *source_dir){

    _ll_node *temp = list->start, *ll_node = NULL;

    //go and find if source_dir exist
    while(temp != NULL){
        if(strcmp(source_dir,temp->sync_info.source_dir) == 0){
            ll_node = temp; //save the node
            break;
        }
        temp = temp->next;
    }

    return ll_node;
}

_ll_node *ll_exist_wd(_link_list *list, int wd){

    //go and find if wd exist
    for(_ll_node *temp = list->start; temp != NULL; temp = temp->next){

        if(temp->sync_info.wd == wd)
            return temp;

    }

    return NULL;

}

void ll_fill_remain(_ll_node *ll_node, _result result, char *last_sync_time, int error_count){

    ll_node->sync_info.result = result;
    ll_node->sync_info.error_count += error_count;
    strcpy(ll_node->sync_info.last_sync_time,last_sync_time);

}

void ll_update_wd(_link_list *list, const char *source_dir, int new_wd){

    _ll_node *ll_node = ll_exist_source_dir(list, source_dir); //Go and find the right _link_node so i can change the wd

    //if not exist. Just to be sure
    if(ll_node == NULL){
        printf("%s not exist\n",source_dir);
        return;
    }

    ll_node->sync_info.wd = new_wd;

}

void ll_pop(_link_list *list){

    _ll_node *temp = list->start;

    list->start = list->start->next;
    list->count--;

    free(temp);

}

void ll_delete(_link_list *list){

    while(ll_is_empty(list) == false)
        ll_pop(list);

}
