#include "store.h"

void insert_node(Node **head, Data data) {
    Node *new_node = malloc(sizeof(Node));
    new_node->data = data;
    new_node->next = *head;
    *head = new_node;
}


int import(FILE *in,char *split, Data data) {
    in = fopen(split, "r");
    if (in == NULL) printf("ERR FILE_OPEN\n");
    int batches = 0;
    char info[81];
    while(fgets(info, 80, in) != NULL) {
        batches++;
        info[strcspn(info, "\r\n")] = '\0';
        char *pos1 = strstr(info , "###");
        int p1 = pos1 - info;
        strncpy(data.pid, info, p1);
        char *pos2 = strstr(info, "@@@");
        int p2 = pos2 - p1 - 3;
        strncpy(data.name, pos1 + 3, p2);
        data.qty = atoi(pos2 + 3);
        char *pos3 = strstr(info, "&&&");
        data.unit_cost = atoi(pos3 + 3);
        data.batch_id = batches;
        
    };
}
