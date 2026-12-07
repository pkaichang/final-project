#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "store.h"
//#include <>

int main(void) {
    FILE *in = NULL, *out = NULL;
    char line[131];
    char pid[16];
    int price=0;
    Product *head = NULL;



    while(fgets(line, sizeof line, stdin) != NULL) {
        line[strcspn(line, "\r\n")] = '\0';

        if (strncmp(line, "IMPORT", 6) == 0) {
            char *split = strtok(line, " ");
            split = strtok(NULL, " ");
            int batches = import(in, split, &head);
            if (batches > 0) printf("OK IMPORT %d\n", batches);
        }

        if (strncmp(line, "PRICE", 5) == 0) {
            char *split = strtok(line, " ");
            split = strtok(NULL, " ");
            strcpy(pid,split);
            split = strtok(NULL, " ");
            price = atoi(split);
        }

        if (strcmp(line, "QUIT") == 0) {
            puts("BYE");
            return 0;
        }
    }
return 0;
}