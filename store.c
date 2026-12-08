
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

/*void create_node() {
    Node *p = malloc(sizeof(Node));
    p->next = NULL;
}*/

/*void insert_front(Node **head, Data data) {
    Node *new_node = malloc(sizeof(Node));
    if (new_node == NULL) return;
    new_node->data = data;
    new_node->next = *head;
    *head = new_node;
}*/

void parse_stock_line(char *info, char *temp_pid
                                , char *temp_name
                                , int *temp_qty
                                , int *temp_unit_cost) {
    char *pos1 = strstr(info, "###");
    char *pos2 = strstr(info, "@@@");
    char *pos3 = strstr(info, "&&&");
    int p1 = pos1 - info;
    int p2 = pos2 - info;
    strncpy(temp_pid, info, p1);
    temp_pid[p1] = '\0';
    strncpy(temp_name, pos1 + 3, p2 - p1 - 3);
    temp_name[p2 - p1 - 3] = '\0';
    *temp_qty = atoi(pos2 + 3);
    *temp_unit_cost = atoi(pos3 + 3);
}

void decide_find_or_create_product() {

}

Product *create_product(char *pid, char *name) {
    Product *new_product = malloc(sizeof(Product));
    if (new_product == NULL) return 0;
    strcpy(new_product->pid,pid);
    strcpy(new_product->name,name);
    new_product->price = -1;
    new_product->first_batch = NULL;
    new_product->next = NULL;
    return new_product;
}

Batch *create_batch(int qty, int unit_cost, int batch_id) {
    Batch *new_batch = malloc(sizeof(Batch));
    if (new_batch == NULL) return 0;
    new_batch->qty = qty;
    new_batch->unit_cost = unit_cost;
    new_batch->batch_id = batch_id;
    new_batch->next = NULL;
    return new_batch;
}

void append_batch(Product *product_target, Batch *batch_target) {
    if (product_target->first_batch == NULL) {
        product_target->first_batch = batch_target; 
    }
    else {
        Batch *temp = product_target->first_batch;
        while(temp->next != NULL) {
            temp = temp->next;
        }
        temp->next = batch_target;
    }
}

Product *find_product(Product *product_head, char *pid) {
    Product *temp = product_head;
    while(temp != NULL && strcmp(temp->pid, pid) != 0) {
        temp = temp->next;
    }
    return temp;
}


int import(FILE *in,char *split, Product **Product) {
    in = fopen(split, "r");
    if (in == NULL) {
        printf("ERR FILE_OPEN\n");
        return 0;
    }
    int batches = 0;
    char info[81];

    char temp_pid[16] = "";
    char temp_name[35] = "";
    int  temp_qty;
    int  temp_unit_cost;
    while(fgets(info, 80, in) != NULL) {
        batches++;
        info[strcspn(info, "\r\n")] = '\0';
        
        parse_stock_line(info, temp_pid
            , temp_name, &temp_qty, &temp_unit_cost);
        
        //.batch_id = batches;
        
    }
    fclose(in);
    return batches;
}
