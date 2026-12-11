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

typedef struct CartItem {
    char pid[16];
    int qty;//how many you want to buy
    struct CartItem *next;
}CartItem;

typedef struct Cart {
    char cid[16];
    CartItem *first_item;
    struct Cart *next;
}Cart;

typedef struct Totals {
    int revenue;
    int cogs;
    int gift_cost;
}Totals;

typedef struct Promo {
    char A[16];
    int N;
    char B[16];
    int P;
    int active;// 0/1
}Promo;


//import stock file
int import(FILE *in,char *split, Product **Product, int batches);

//store the product info and batches
void parse_stock_line(char *info, char *temp_pid
                                , char *temp_name
                                , int *temp_qty
                                , int *temp_unit_cost);


Product *create_product(char *pid, char *name);


Batch *create_batch(int qty, int unit_cost, int batch_id);


void append_batch(Product *product_target, Batch *batch_target);


Product *find_product(Product *product_head, char *pid);


Product *get_product_tail(Product **product_head);


void set_price(Product *product_head, char *pid, int price);


void query(Product *product_head, char *pid);


void report(Product *product_head, Totals *totals);
int sort_pid(const void *a, const void *b);

Cart *create_cart(char *cid);

CartItem *create_cartitem(char *pid, int qty);

Cart *link_cart(Cart *cart_head, char *cid);

Cart *find_cart(Cart *cart_head, char *cid);
//NULL:no cart have pid
CartItem *find_cartitem(Cart *cart_head, char *cid, char *pid);

void add(Product *product_head, Cart *cart_head, char *cid, char *pid, int qty);

int get_stock(Product *product);

Cart *checkout(Product *product_head, Cart *cart_head, Totals *totals, Promo *promo, char *cid);

int sort_cartitem_pid(const void *a, const void *b);

//return new cart_head
Cart *remove_cart(Cart *cart_head,char *cid);

//return COST
int take_stock(Product *product, int qty);

void promof(Promo *promo);

Product *pick_gift(Product *product_head);
int sort_gift(const void *a, const void *b);

void save(FILE *out, int batches, Product *product_head, Promo *promo, Totals *totals);

Product *free_all(Product *product_head);

Cart *free_all_carts(Cart *c_head);

void load(FILE *in, int *batches, Product **product_head,
          Promo *promo, Totals *totals);

#endif
