#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "store.h"
//#include <>

int main(void) {
    FILE *in = NULL, *out = NULL;
    int batches = 0;
    char line[131];
    char pid[16];
    char cid[16];
    int price=0;
    int qty;
    Product *head = NULL;
    Cart *c_head = NULL;



    while(fgets(line, sizeof line, stdin) != NULL) {
        int batches_this_import = 0;
        line[strcspn(line, "\r\n")] = '\0';

        if (strncmp(line, "IMPORT", 6) == 0) {
            char *split = strtok(line, " ");
            split = strtok(NULL, " ");
            batches_this_import += import(in, split, &head, batches);
            batches += batches_this_import;
            if (batches_this_import > 0) printf("OK IMPORT %d\n", batches_this_import);
        }

        if (strncmp(line, "PRICE", 5) == 0) {
            char *split = strtok(line, " ");
            split = strtok(NULL, " ");
            strcpy(pid, split);
            split = strtok(NULL, " ");
            price = atoi(split);
            set_price(head, pid, price);
        }

        if (strncmp(line, "QUERY", 5) == 0) {
            char *split = strtok(line, " ");
            split = strtok(NULL, " ");
            strcpy(pid, split);
            query(head, pid);
        }

        if (strncmp(line, "REPORT", 6) == 0) {
            report(head);
        }

        if (strncmp(line, "CART", 4) == 0) {
            char *split = strtok(line, " ");
            split = strtok(NULL, " ");
            strcpy(cid, split);
            c_head = link_cart(c_head, cid);
        }

        if (strncmp(line, "ADD", 3) == 0) {
            char *split = strtok(line, " ");
            split = strtok(NULL, " ");
            strcpy(cid, split);
            split = strtok(NULL, " ");
            strcpy(pid, split);
            split = strtok(NULL, " ");
            qty = atoi(split);
            add(head, c_head, cid, pid, qty);
        }

        if (strncmp(line, "CHECKOUT", 8) == 0) {
            char *split = strtok(line , " ");
            split = strtok(NULL, " ");
            strcpy(cid, split);
            c_head = checkout(head, c_head, cid);
        }

        if (strcmp(line, "QUIT") == 0) {
            puts("BYE");
            return 0;
        }

    }
return 0;
}