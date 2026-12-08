#ifndef STORE_H
#define STORE_H

#define MAX_ID_LEN    16   /* 1~15 字元 + '\0' */
#define MAX_NAME_LEN  32   /* 1~31 字元 + '\0' */
#define MAX_CARTS     10
#define MAX_PRODUCTS  100

/* 進貨批次節點 (FIFO 佇列，由 head 取貨、tail 新增) */
typedef struct Batch {
    int id;
    int qty;
    int unit_cost;
    struct Batch *next;
} Batch;

/* 商品節點 (Linked List， pid ASCII 順序插入) */
typedef struct Product {
    char pid[MAX_ID_LEN];
    char name[MAX_NAME_LEN];
    int price;             /* -1 代表尚未設定售價 */
    Batch *head;           /* 最舊的批次 */
    Batch *tail;           /* 最新的批次 */
    struct Product *next;
} Product;

/* 購物車內的單項商品 */
typedef struct {
    char pid[MAX_ID_LEN];
    int qty;
} CartItem;

/* 購物車 (最多 10 個同時開啟，且單一系統最多 100 種商品) */
typedef struct {
    int active;            /* 1 = 開啟中, 0 = 空/已關閉 */
    char cid[MAX_ID_LEN];
    CartItem items[MAX_PRODUCTS];
    int item_count;
} Cart;

/* 促銷規則 (同時最多 1 組) */
typedef struct {
    int active;            /* 1 = 有促銷, 0 = 無 */
    char pid_a[MAX_ID_LEN];
    int min_qty;
    char pid_b[MAX_ID_LEN];
    int percent;
} Promo;

/* 整個商店系統的狀態 */
typedef struct {
    Product *products;     /* 商品 Linked List 的開頭 */
    int next_batch_id;     /* 全域下一個 batch ID，初始為 1 */
    Promo promo;
    Cart carts[MAX_CARTS];
    int revenue;           /* 累計營業額 */
    int cogs;              /* 累計銷貨成本 */
    int gift_cost;         /* 累計贈品成本 */
} Store;

/* 系統初始化與結束釋放 */
void store_init(Store *s);
void store_free(Store *s);

#endif
Product *find_product(Store *s, const char *pid);
Product *use_in_import_product(Store *s, const char *pid, const char *name);
void append_batch(Product *p, int batch_id, int qty, int unit_cost);
void cmd_import(Store *s, const char *filename);
void cmd_price(Store *s, const char *pid, int price);
void cmd_query(Store *s, const char *pid);
void cmd_report(const Store *s);
void cmd_cart(Store *s, const char *cid);
void cmd_add(Store *s, const char *cid, const char *pid, int qty);
void cmd_checkout(Store *s, const char *cid);
void cmd_promo(Store *s, const char *pid_a, int min_qty, const char *pid_b, int percent);
void cmd_save(const Store *s, const char *filename);
void cmd_load(Store *s, const char *filename);

