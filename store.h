#ifndef STORE_H
#define STORE_H

#include <stdio.h>

typedef struct Batch {
    int  qty;
    int  unit_cost;
    int  batch_id;

    struct Batch *next;
    //Batch.next 則指向同商品的下一個批次
}Batch;

typedef struct Product {
    char pid[16];
    char name[35];
    int  price;

    Batch *first_batch;
    //Product.first_batch 指向這個商品最舊的批次
    struct Product *next;
    //Product.next 指向下一個商品
}Product;


int import(FILE *in,char *split, Product **Product);

void create_node();


void insert_Product_front(Product **head, Data data);



#endif
