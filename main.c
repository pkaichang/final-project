#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

int main(void) {
    FILE *in = NULL, *out = NULL;
    int batches = 0;
    char line[256];
    char pid[16];
    char cid[16];
    int price=0;
    int qty;
    Product *head = NULL;
    Cart *c_head = NULL;
    Totals totals = {0,0,0};
    Promo promo;
    promo.active = 0;


    while(fgets(line, sizeof line, stdin) != NULL) {
        int batches_this_import = 0;
        line[strcspn(line, "\r\n")] = '\0';

        if (strncmp(line, "IMPORT", 6) == 0) {
            char *split = strtok(line, " ");
            split = strtok(NULL, " ");
            batches_this_import += import(split, &head, batches);
            batches += batches_this_import;
            if (batches_this_import > 0) printf("OK IMPORT %d\n", batches_this_import);
        }

        else if (strncmp(line, "PRICE", 5) == 0) {
            char *split = strtok(line, " ");
            split = strtok(NULL, " ");
            strcpy(pid, split);
            split = strtok(NULL, " ");
            price = atoi(split);
            set_price(head, pid, price);
        }

        else if (strncmp(line, "QUERY", 5) == 0) {
            char *split = strtok(line, " ");
            split = strtok(NULL, " ");
            strcpy(pid, split);
            query(head, pid);
        }

        else if (strncmp(line, "REPORT", 6) == 0) {
            report(head, &totals);
        }

        else if (strncmp(line, "CART", 4) == 0) {
            char *split = strtok(line, " ");
            split = strtok(NULL, " ");
            strcpy(cid, split);
            c_head = link_cart(c_head, cid);
        }

        else if (strncmp(line, "ADD", 3) == 0) {
            char *split = strtok(line, " ");
            split = strtok(NULL, " ");
            strcpy(cid, split);
            split = strtok(NULL, " ");
            strcpy(pid, split);
            split = strtok(NULL, " ");
            qty = atoi(split);
            add(head, c_head, cid, pid, qty);
        }

        else if (strncmp(line, "CHECKOUT", 8) == 0) {
            char *split = strtok(line , " ");
            split = strtok(NULL, " ");
            strcpy(cid, split);
            c_head = checkout(head, c_head, &totals, &promo, cid);
        }

        else if (strncmp(line, "PROMO", 5) == 0) {
            char *split = strtok(line, " ");
            split = strtok(NULL, " ");
            strcpy(promo.A, split);
            split = strtok(NULL, " ");
            promo.N = atoi(split);
            split = strtok(NULL, " ");
            strcpy(promo.B, split);
            split = strtok(NULL, " ");
            promo.P = atoi(split);
            promof(&promo);
        }

        else if (strncmp(line, "SAVE", 4) == 0) {
            char *split = strtok(line, " ");
            split = strtok(NULL, " ");
            out = fopen(split, "w");
            if (out == NULL) {
                printf("ERR FILE_OPEN\n");
                continue;
            }
            save(out, batches + 1, head, &promo, &totals);
            fclose(out);
        }

        else if (strncmp(line, "LOAD", 4) == 0) {
            char *split = strtok(line, " ");
            split = strtok(NULL, " ");
            in = fopen(split, "r");
            if (in == NULL) {
                printf("ERR FILE_OPEN\n");
                continue;
            }
            c_head = free_all_carts(c_head);
            load(in, &batches, &head, &promo, &totals);
            fclose(in);
        }

        else if (strcmp(line, "QUIT") == 0) {
            head = free_all(head);
            c_head = free_all_carts(c_head);
            puts("BYE");
            return 0;
        }

    }
return 0;
}