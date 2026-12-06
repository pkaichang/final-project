#ifndef STORE_H
#define STORE_H

#include <stdio.h>


typedef struct Data {
    char pid[16];
    char name[35];
    int  qty;
    int  unit_cost;
    int  batch_id;
}Data;

typedef struct Node {
    Data data;
    struct Node *next;
}Node;

int import(FILE *in,char *split, Data data);

void insert_node(Node **head, Data data);

#endif
