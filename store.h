#ifndef STORE_H
#define STORE_H

#include <stdio.h>

typedef struct Data {
    char pid[16];
    char name[35];
    int  qty;
    int  unit_cost;
}Data;

typedef struct Node {
    Data data;
    struct Node *next;
}Node;

void import(FILE *in,char *split);

#endif
