#include "store.h"


void import(FILE *in,char *split) {
    in = fopen(split, "r");
    if (in == NULL) printf("ERR FILE_OPEN\n");
}
