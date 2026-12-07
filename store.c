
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


int import(FILE *in,char *split, Product **Product) {
    in = fopen(split, "r");
    if (in == NULL) printf("ERR FILE_OPEN\n");
    int batches = 0;
    char info[81];
    while(fgets(info, 80, in) != NULL) {
        batches++;
        info[strcspn(info, "\r\n")] = '\0';
        char *pos1 = strstr(info , "###");
        char *pos2 = strstr(info, "@@@");
        char *pos3 = strstr(info, "&&&");
        int p1 = pos1 - info;
        int p2 = pos2 - info;
        strncpy(.pid, info, p1);
        strncpy(.name, pos1 + 3, p2 - p1 - 3);
        .qty = atoi(pos2 + 3);
        .unit_cost = atoi(pos3 + 3);
        .batch_id = batches;
    };
}
