#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "store.h"

void parse_stock_line(char *info, char *temp_pid
                                , char *temp_name
                                , int *temp_qty
                                , int *temp_unit_cost) {
    char *pos1 = strstr(info, "###");
    char *pos2 = strstr(info, "@@@");
    char *pos3 = strstr(info, "&&&");
    int p1 = pos1 - info;
    int p2 = pos2 - info;
    strncpy(temp_pid, info, p1);
    temp_pid[p1] = '\0';
    strncpy(temp_name, pos1 + 3, p2 - p1 - 3);
    temp_name[p2 - p1 - 3] = '\0';
    *temp_qty = atoi(pos2 + 3);
    *temp_unit_cost = atoi(pos3 + 3);
    return;
}


Product *create_product(char *pid, char *name) {
    Product *new_product = malloc(sizeof(Product));
    if (new_product == NULL) return 0;
    strcpy(new_product->pid,pid);
    strcpy(new_product->name,name);
    new_product->price = -1;
    new_product->first_batch = NULL;
    new_product->next = NULL;
    return new_product;
}



Batch *create_batch(int qty, int unit_cost, int batch_id) {
    Batch *new_batch = malloc(sizeof(Batch));
    if (new_batch == NULL) return 0;
    new_batch->qty = qty;
    new_batch->unit_cost = unit_cost;
    new_batch->batch_id = batch_id;
    new_batch->next = NULL;
    return new_batch;
}

void append_batch(Product *product_target, Batch *batch_target) {
    if (product_target->first_batch == NULL) {
        product_target->first_batch = batch_target; 
    }
    else {
        Batch *temp = product_target->first_batch;
        while(temp->next != NULL) {
            temp = temp->next;
        }
        temp->next = batch_target;
    }
    return;
}

Product *find_product(Product *product_head, char *pid) {
    Product *temp = product_head;
    while(temp != NULL && strcmp(temp->pid, pid) != 0) {
        temp = temp->next;
    }
    return temp;
}

Product *get_product_tail(Product **product_head) {
    Product *temp = *product_head;
    while(temp->next != NULL) {
        temp = temp->next;
    }
    return temp;
}

Cart *create_cart(char *cid) {
    Cart *new_cart = malloc(sizeof(Cart));
    if (new_cart == NULL) return 0;
    strcpy(new_cart->cid,cid);
    new_cart->first_item = NULL;
    new_cart->next = NULL;
    return new_cart;
}

CartItem *create_cartitem(char *pid, int qty) {
    CartItem *new_cartitem = malloc(sizeof(CartItem));
    if (new_cartitem == NULL) return 0;

    strcpy(new_cartitem->pid, pid);
    new_cartitem->qty = qty;
    new_cartitem->next = NULL;
    return new_cartitem;
}

Cart *link_cart(Cart *cart_head, char *cid) {
    Cart *new_cart = create_cart(cid);
    if (new_cart == NULL) return cart_head;
    if (cart_head == NULL) {
        cart_head = new_cart;
    }
    else {
        Cart *temp = cart_head;
        while(temp->next != NULL) {
            temp = temp->next;
        }
        temp->next = new_cart;
    }
    printf("OK CART %s\n", cid);
    return cart_head;
}

Cart *find_cart(Cart *cart_head, char *cid) {
    Cart *temp = cart_head;
    while(temp != NULL && strcmp(temp->cid, cid) != 0) {
        temp = temp->next;
    }
    return temp;
}

CartItem *find_cartitem(Cart *cart_head, char *cid, char *pid) {
    Cart *temp = find_cart(cart_head, cid);
    if (temp == NULL) {
        printf("ERR NO_CART\n");
        return 0;
    }
    CartItem *item = temp->first_item;
    while(item != NULL && strcmp(item->pid, pid) != 0) {
        item = item->next;
    }
    return item;
}

void add(Product *product_head, Cart *cart_head, char *cid, char *pid, int qty) {
    Cart *the_cart = find_cart(cart_head, cid);
    if (the_cart == NULL) {
        printf("ERR NO_CART\n");
        return;
    }
    if (find_product(product_head, pid) == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }
    CartItem *temp = find_cartitem(cart_head, cid, pid);//NULL:no pid
    if (temp == NULL) {
        if (the_cart->first_item == NULL) {//cart has 0 item
            the_cart->first_item = create_cartitem(pid, qty);
            temp = the_cart->first_item;
        }
        else {
            temp = the_cart->first_item;
            while(temp->next != NULL) {
                temp = temp->next;
            }
            temp->next = create_cartitem(pid, qty);
            temp = temp->next;
        }
    }
    else {
        temp->qty += qty;
    }
    if (temp == NULL) return;
    printf("OK ADD %s %s %d\n", cid, pid, temp->qty);
    return;
}

int get_stock(Product *product) {
    int stock = 0;
    Batch *temp = product->first_batch;
    while(temp != NULL) {
        stock += temp->qty;
        temp = temp->next;
    }
    return stock;
}

/*
RECEIPT <cid>
  <pid> x<qty> @<price> = <subtotal>
TOTAL <total>
COST <cost>
<gift_lines>
PROFIT <profit>
*/
Cart *checkout(Product *product_head, Cart *cart_head, Totals *totals, Promo *promo, char *cid) {
    int COST = 0;
    int TOTAL = 0;//營收
    int apply_active = 0;
    Cart *the_cart = find_cart(cart_head, cid);
    if (the_cart == NULL) {
        printf("ERR NO_CART\n");
        return cart_head;
    }
    CartItem *the_cartitem = the_cart->first_item;
    CartItem *record[101];
    int i = 0;
    while (the_cartitem != NULL) {
        record[i++] = the_cartitem;
        the_cartitem = the_cartitem->next;
    }
    qsort(record, i, sizeof(CartItem*), sort_cartitem_pid);
    for(int j = 0; j < i; j++) {
        //check that pid has a price
        Product *the_product = find_product(product_head, record[j]->pid);
        if (the_product->price == -1) {
            printf("ERR NO_PRICE\n");
            cart_head = remove_cart(cart_head, cid);
            return cart_head;
        }
        //get stock
        int stock = get_stock(the_product);
        if (stock < record[j]->qty) {
            printf("ERR INSUFFICIENT %s\n", record[j]->pid);
            cart_head = remove_cart(cart_head, cid);
            return cart_head;
        }
        if (promo->active == 1)
        if (strcmp(record[j]->pid, promo->A) == 0 && record[j]->qty >= promo->N) {
            apply_active = 1;
        }
    }
    printf("RECEIPT %s\n", cid);
    for(int j = 0; j < i; j++) {
        int sub_TOTAL;
        int sub_COST = take_stock(find_product(product_head, record[j]->pid), record[j]->qty);
        COST += sub_COST;
        if (apply_active == 1 && strcmp(record[j]->pid, promo->B) == 0) {
            sub_TOTAL = (find_product(product_head, record[j]->pid)->price * record[j]->qty * promo->P + 50) / 100;
            printf("  %s x%d @%d *%d%% = %d\n", record[j]->pid, record[j]->qty, find_product(product_head, record[j]->pid)->price,promo->P , sub_TOTAL);
        }
        else {
            sub_TOTAL = find_product(product_head, record[j]->pid)->price * record[j]->qty;
            printf("  %s x%d @%d = %d\n", record[j]->pid, record[j]->qty, find_product(product_head, record[j]->pid)->price, sub_TOTAL);
        }
        TOTAL += sub_TOTAL;
    }
    
    totals->revenue += TOTAL;
    totals->cogs += COST;
    printf("TOTAL %d\n", TOTAL);
    printf("COST %d\n", COST);
    int gift_num = 0;
    int gift_cost = 0;
    gift_num += (TOTAL / 1000);
    if (gift_num != 0) {
        for (int j = 0; j < gift_num; j++) {
            Product *gift = pick_gift(product_head);
            if (gift == NULL && j == 0) {
                printf("GIFT none\n");
                printf("GIFT_SHORT %d\n", gift_num);
                break;
            }
            else if (gift == NULL && j != 0) {
                printf("GIFT_SHORT %d\n", gift_num - j);
                break;
            }
            int gift_unit_cost = take_stock(gift, 1);
            gift_cost += gift_unit_cost;
            printf("GIFT %s @%d\n", gift->pid, gift_unit_cost);
        }
        totals->gift_cost += gift_cost;
    }
    else {
    printf("GIFT none\n");
    }
    printf("PROFIT %d\n", TOTAL - COST - gift_cost);
    cart_head = remove_cart(cart_head, cid);
    return cart_head;
}

//成本
int take_stock(Product *product, int qty) {
    int remain = qty;
    int COST = 0;
    Batch *current_batch = product->first_batch;
    while(current_batch != NULL && remain > 0) {
        if (remain > current_batch->qty) {
            remain -= current_batch->qty;
            COST += current_batch->qty * current_batch->unit_cost;
            current_batch->qty = 0;//要先更新商品的 first_batch，再釋放舊批次。
            product->first_batch = current_batch->next;
            free(current_batch);
            current_batch = product->first_batch;
        }
        else if (remain < current_batch->qty) {
            current_batch->qty -= remain;
            COST += remain * current_batch->unit_cost;
            remain = 0;
        }
        else {
            COST += remain * current_batch->unit_cost;
            current_batch->qty = 0;
            remain = 0;
            product->first_batch = current_batch->next;
            free(current_batch);
            current_batch = product->first_batch;
        }
    }
    return COST;
}


int sort_cartitem_pid(const void *a, const void *b) {
    const CartItem *x = *(CartItem *const *)a;
    const CartItem *y = *(CartItem *const *)b;
    if (strcmp(x->pid, y->pid) < 0) return -1;
    if (strcmp(x->pid, y->pid) > 0) return 1;
    return 0;
}

Cart *remove_cart(Cart *cart_head,char *cid) {
    Cart *current_cart = cart_head;
    Cart *previous_cart = NULL;
    CartItem *current_cartitem = NULL;
    CartItem *previous_cartitem = NULL;
    while(current_cart != NULL && strcmp(current_cart->cid, cid) != 0) {
        previous_cart = current_cart;
        current_cart = current_cart->next;
    }
    if (current_cart == NULL) {//can't find
        return cart_head;
    }

    if (previous_cart == NULL) {//remove head's item, head
        cart_head = cart_head->next;//link
    }
    else {//remove middle
        previous_cart->next = current_cart->next;//link
    }

    previous_cartitem = current_cart->first_item;
    current_cartitem = previous_cartitem;
    while(current_cartitem != NULL) {
        
        current_cartitem = current_cartitem->next;
        free(previous_cartitem);
        previous_cartitem = current_cartitem;
    }
    free(current_cart);

    return cart_head;
}


int import(FILE *in,char *split, Product **product, int batches) {
    in = fopen(split, "r");
    if (in == NULL) {
        printf("ERR FILE_OPEN\n");
        return 0;
    }
    char info[81];
    char temp_pid[16] = "";
    char temp_name[35] = "";
    int  temp_qty;
    int  temp_unit_cost;
    int  batches_in_this_import = 0;
    while(fgets(info, 80, in) != NULL) {
        batches++;
        batches_in_this_import++;
        info[strcspn(info, "\r\n")] = '\0';
        
        parse_stock_line(info, temp_pid
        , temp_name, &temp_qty, &temp_unit_cost);
        if (*product != NULL) {//not the first product
            Product *temp_product = find_product(*product, temp_pid);
            if (temp_product == NULL) {//this product is new
                Product *temp_product_tail = get_product_tail(product);//find the last product
                temp_product_tail->next = create_product(temp_pid, temp_name);//link the new product

                Batch *temp_batch = create_batch(temp_qty, temp_unit_cost, batches);//create a new batch
                append_batch(temp_product_tail->next, temp_batch);//link the batch under this product (temp_product_tail->next)
            }
            else {//already have this product
                Batch *temp_batch = create_batch(temp_qty, temp_unit_cost, batches);//create a new batch
                append_batch(temp_product, temp_batch);//link the batch under this product (temp_product)
            }
        }
        else {//no any product yet
            *product = create_product(temp_pid, temp_name);//link this product as head
            Batch *temp_batch = create_batch(temp_qty, temp_unit_cost, batches);//create the first batch
            append_batch(*product, temp_batch);//link the batch under this product (*product)
        }   
        
    }
    fclose(in);
    return batches_in_this_import;
}

void set_price(Product *product_head, char *pid, int price) {
    Product *temp = find_product(product_head, pid);
    if (temp == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }
    temp->price = price;
    printf("OK PRICE %s %d\n", pid, price);
    return;
}

void query(Product *product_head, char *pid) {
    int batch_id;
    int qty;
    int unit_cost;
    int price;
    int stock = 0;
    Product *temp = find_product(product_head, pid);
    if (temp == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }
    price = temp->price;
    Batch *scan_batch = temp->first_batch;
    while(scan_batch != NULL) {//get total stocks
        stock += scan_batch->qty;
        scan_batch = scan_batch->next;
    }
    if (price != -1) {
        printf("QUERY %s %s price=%d stock=%d\n", temp->pid, temp->name, price, stock);
    }
    else {
        printf("QUERY %s %s price=none stock=%d\n", temp->pid, temp->name, stock);
    }
    scan_batch = temp->first_batch;
    if (stock == 0) return;
    while(scan_batch != NULL) {//get every single batch info
        batch_id = scan_batch->batch_id;
        qty = scan_batch->qty; 
        unit_cost = scan_batch->unit_cost;
        printf("  #%d qty=%d cost=%d\n", batch_id, qty, unit_cost);
        scan_batch = scan_batch->next;
    }
    return;
}

/*
REPORT
  <pid> stock=<stock> value=<value>
  ...
REVENUE <revenue>
COGS <cogs>
GIFTCOST <gift_cost>
PROFIT <profit>
*/

//stock greater than 0

void report(Product *product_head, Totals *totals) {
    printf("REPORT\n");
    Product *temp_product = product_head;
    if (temp_product == NULL) {
        printf("REVENUE %d\n", totals->revenue);
        printf("COGS %d\n", totals->cogs);
        printf("GIFTCOST %d\n", totals->gift_cost);
        printf("PROFIT %d\n", totals->revenue - totals->cogs - totals->gift_cost);
        return;
    }
    int stock = 0;
    int value = 0;

    Product *record[101];
    int i = 0;
    while(temp_product != NULL) {
        stock = 0;

        Batch *temp_batch = temp_product->first_batch;
        while(temp_batch != NULL) {
            stock += temp_batch->qty;
            if (stock > 0) {
                record[i++] = temp_product;
                break;
            }
        }
        temp_product = temp_product->next;
    }

    qsort(record, i, sizeof(Product*), sort_pid);
    for(int j = 0; j < i; j++) {
        stock = 0;
        value = 0;
        Batch *temp_batch = record[j]->first_batch;

        while(temp_batch != NULL) {
            stock += temp_batch->qty;
            value += (temp_batch->qty * temp_batch->unit_cost);
            temp_batch = temp_batch->next;
        }
        if (stock > 0)
            printf("  %s stock=%d value=%d\n",record[j]->pid, stock, value);
    }
    /*REVENUE <revenue>
    COGS <cogs>
    GIFTCOST <gift_cost>
    PROFIT <profit>*/
    printf("REVENUE %d\n", totals->revenue);
    printf("COGS %d\n", totals->cogs);
    printf("GIFTCOST %d\n", totals->gift_cost);
    printf("PROFIT %d\n", totals->revenue - totals->cogs - totals->gift_cost);
}

/*
while(temp_product != NULL) {
        stock = 0;
        value = 0;

        Batch *temp_batch = temp_product->first_batch;
        while(temp_batch != NULL) {
            stock += temp_batch->qty;
            value += (temp_batch->qty * temp_batch->unit_cost);
            temp_batch = temp_batch->next;
        }
        if (stock > 0)
            printf("  %s stock=%d value=%d\n",temp_product->pid, stock, value);
        temp_product = temp_product->next;
    }
*/

int sort_pid(const void *a, const void *b) {
    const Product *x = *(Product *const *)a;
    const Product *y = *(Product *const *)b;
    if (strcmp(x->pid, y->pid) < 0) return -1;
    if (strcmp(x->pid, y->pid) > 0) return 1;
    return 0;
}

void promof(Promo *promo) {
    promo->active = 1;
    printf("OK PROMO\n");
    return;
}

Product *pick_gift(Product *product_head) {
    Product *product = product_head;
    Product *record[101];
    int i = 0;
    while(product != NULL) {
        if (product->price != -1 && product->first_batch != NULL && product->first_batch->qty != 0) {
            record[i++] = product;
        }
        product = product->next;
    }
    if (i == 0) return NULL;
    qsort(record, i, sizeof(Product*), sort_gift);
    return record[0];
}

int sort_gift(const void *a, const void *b) {
    const Product *x = *(Product *const *)a;
    const Product *y = *(Product *const *)b;
    if (x->price - x->first_batch->unit_cost < 
        y->price - y->first_batch->unit_cost)//x在前
        return -1;
    if (x->price - x->first_batch->unit_cost > 
        y->price - y->first_batch->unit_cost)
        return 1;
    if (strcmp(x->pid, y->pid) < 0) return -1;
    if (strcmp(x->pid, y->pid) > 0) return 1;
    return 0;
}

void save(FILE *out, int batches, Product *product_head, Promo *promo, Totals *totals) {
    fprintf(out, "NEXT_BATCH %d\n", batches);

    Product *product = product_head;
    int product_count = 0;
    Product *record[101];
    while(product != NULL) {
        record[product_count++] = product;
        product = product->next;
    }
    fprintf(out, "PRODUCTS %d\n", product_count);

    qsort(record, product_count, sizeof(Product*), sort_pid);
    for(int i = 0; i < product_count; i++) {
        fprintf(out, "%s %d\n", record[i]->pid, record[i]->price);
        fprintf(out, "%s\n", record[i]->name);
    }

    fprintf(out, "PROMO %d\n", promo->active);
    if (promo->active == 1)
        fprintf(out, "%s %d %s %d\n", promo->A,
        promo->N, promo->B, promo->P);

    fprintf(out, "TOTALS %d %d %d\n", totals->revenue, totals->cogs, totals->gift_cost);

    int batch_count = 0;
    for(int i = 0; i < product_count; i++) {
        if (record[i]->first_batch == NULL)
            continue;
        Batch *batch = record[i]->first_batch;
        while(batch != NULL) {
            batch_count++;
            batch = batch->next;
        }
    }
    fprintf(out, "BATCHES %d\n", batch_count);

    for(int i = 0; i < product_count; i++) {
        if (record[i]->first_batch == NULL)
            continue;
        Batch *batch = record[i]->first_batch;
        while(batch != NULL) {
            fprintf(out, "%s %d %d %d\n", record[i]->pid, 
            batch->batch_id, batch->qty, batch->unit_cost);
            batch = batch->next;
        }
    }
    printf("OK SAVE\n");
    return;
}

Product *free_all(Product *product_head) {
    Product *pre_product = product_head;
    Product *cur_product = product_head;
    Batch *pre_batch = NULL;
    Batch *cur_batch = NULL;

    if (product_head == NULL) return NULL;

    while(cur_product != NULL) {
        if (cur_product->first_batch != NULL) {
            pre_batch = cur_product->first_batch;
            cur_batch = pre_batch;
            while(pre_batch != NULL) {
                cur_batch = cur_batch->next;
                free(pre_batch);
                pre_batch = cur_batch;
            }
        }
        cur_product = cur_product->next;
    }
    cur_product = product_head;
    while(pre_product != NULL) {
        cur_product = cur_product->next;
        free(pre_product);
        pre_product = cur_product;
    }
    return NULL;
}

Cart *free_all_carts(Cart *c_head) {
    while(c_head != NULL) {
        c_head = remove_cart(c_head, c_head->cid);
    }
    return NULL;
}

void load(FILE *in, int *batches, Product **product_head,
          Promo *promo, Totals *totals) {
    char line[131];
    int next_batch_id;
    int product_count;
    int batch_count;
    Product *tail = NULL;

    /* 清除原本的商品與批次 */
    *product_head = free_all(*product_head);

    /* 1. NEXT_BATCH */
    fgets(line, sizeof line, in);
    sscanf(line, "NEXT_BATCH %d", &next_batch_id);

    /* main 的 batches 記錄最後使用的編號 */
    *batches = next_batch_id - 1;

    /* 2. PRODUCTS */
    fgets(line, sizeof line, in);
    sscanf(line, "PRODUCTS %d", &product_count);

    for (int i = 0; i < product_count; i++) {
        char pid[16];
        char name[35];
        int price;

        /* 商品的第一行：pid price */
        fgets(line, sizeof line, in);
        sscanf(line, "%15s %d", pid, &price);

        /* 商品的第二行：完整名稱，保留空白 */
        fgets(name, sizeof name, in);
        name[strcspn(name, "\r\n")] = '\0';

        Product *new_product = create_product(pid, name);
        if (new_product == NULL) exit(EXIT_FAILURE);

        /* 還原售價，包含未定價的 -1 */
        new_product->price = price;

        /* 接到商品串列尾端 */
        if (*product_head == NULL) {
            *product_head = new_product;
        } else {
            tail->next = new_product;
        }
        tail = new_product;
    }

    /* 3. PROMO */
    fgets(line, sizeof line, in);
    sscanf(line, "PROMO %d", &promo->active);

    if (promo->active == 1) {
        fgets(line, sizeof line, in);
        sscanf(line, "%15s %d %15s %d",
               promo->A, &promo->N, promo->B, &promo->P);
    }

    /* 4. TOTALS */
    fgets(line, sizeof line, in);
    sscanf(line, "TOTALS %d %d %d",
           &totals->revenue, &totals->cogs, &totals->gift_cost);

    /* 5. BATCHES */
    fgets(line, sizeof line, in);
    sscanf(line, "BATCHES %d", &batch_count);

    for (int i = 0; i < batch_count; i++) {
        char pid[16];
        int batch_id, qty, unit_cost;

        fgets(line, sizeof line, in);
        sscanf(line, "%15s %d %d %d",
               pid, &batch_id, &qty, &unit_cost);

        Product *product = find_product(*product_head, pid);
        Batch *batch = create_batch(qty, unit_cost, batch_id);
        if (batch == NULL) exit(EXIT_FAILURE);

        /* 檔案已按 FIFO 排列，依序接到尾端 */
        append_batch(product, batch);
    }

    printf("OK LOAD\n");
}

