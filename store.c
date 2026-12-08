#include "store.h"
#include<stdlib.h>
#include<string.h>
#include<stdio.h>

     void store_init(Store *s){
        memset( s, 0 , sizeof(*s));
        s->next_batch_id = 1 ;
    }
     void store_free(Store *s) {
        Product *p = s->products; //從第一個product開始
        while (p != NULL) {
            Product *next_p = p->next; //先記下一個product
        /* 把product底下的all Batch free */
        Batch *b = p->head;
        while (b != NULL) {
            Batch *next_b = b->next;
            free(b);
            b = next_b;//移到下一個batch
        }
            free(p);    /* free product */
            p = next_p; /* 移到下一個product */
    }
            s->products = NULL;
}
/* step1b */
Product *find_product(Store *s, const char *pid) {//尋找商品，找不到回傳 NULL
    Product *p = s->products;
    while (p != NULL) {
        int cmp = strcmp(p->pid, pid);
        if (cmp == 0) return p;
        if (cmp > 0) break; /* 因為串列由小到大已排序，超過就不用找了 */
        if (cmp<0)p = p->next;
    }
    return NULL;
}

/* 找商品，找不到就依 pid ASCII 順序插入新商品 */
Product *use_in_import_product(Store *s, const char *pid, const char *name) {//只有在進貨時能用，找不到就創建一個新商品(product 的箱子)
    Product *prev = NULL;
    Product *curr = s->products;

    while (curr != NULL && strcmp(curr->pid, pid) < 0) {//這個迴圈結束時strcmp>=0
        prev = curr;
        curr = curr->next;
    }

    /* 已經存在，直接回傳 */
    if (curr != NULL && strcmp(curr->pid, pid) == 0) {
        return curr;
    }

    /* 不存在，malloc 新商品節點 */
    Product *new_p = malloc(sizeof(Product));
    if (new_p == NULL) exit(1);

    strcpy(new_p->pid, pid);
    strcpy(new_p->name, name);
    new_p->price = -1; /* 未設定售價時令=-1 */
    new_p->head = NULL;
    new_p->tail = NULL;
    new_p->next = curr;

    if (prev == NULL) {
        s->products = new_p;
    } else {
        prev->next = new_p;
    }
    return new_p;
}

/* 把新批次接到商品的 tail (FIFO 尾端) */
void append_batch(Product *p, int batch_id, int qty, int unit_cost) {
    Batch *b = malloc(sizeof(Batch));
    if (b == NULL) exit(1);

    b->id = batch_id;
    b->qty = qty;
    b->unit_cost = unit_cost;
    b->next = NULL;

    if (p->tail == NULL) {
        p->head = b;
    } else {
        p->tail->next = b;
    }
    p->tail = b;
}

/* IMPORT <file> 處理類似這樣的東西P001###Coca Cola 330ml@@@50&&&18 */
void cmd_import(Store *s, const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;//開不了黨就直接結束import 寒士
    }

    char buf[256];
    int count = 0;

    while (fgets(buf, sizeof(buf), fp) != NULL) {
        buf[strcspn(buf, "\r\n")] = '\0';
        if (buf[0] == '\0') continue;

        char *p1 = strstr(buf, "###");
        char *p2 = (p1 != NULL) ? strstr(p1 + 3, "@@@") : NULL;
        char *p3 = (p2 != NULL) ? strstr(p2 + 3, "&&&") : NULL;
        if (p1 == NULL || p2 == NULL || p3 == NULL) continue;

        /* 切出 pid */
        char pid[MAX_ID_LEN];
        int pid_len = (int)(p1 - buf);// 終點座標減起始點座標=字串長度
        if (pid_len >= MAX_ID_LEN) {pid_len = MAX_ID_LEN - 1;}//防止超過最大id限制
        memcpy(pid, buf, (size_t)pid_len);//從buf貼到pid
        pid[pid_len] = '\0';

        /* 切出 name (保留所有空白) */
        char name[MAX_NAME_LEN];
        char *name_start = p1 + 3;
        int name_len = (int)(p2 - name_start);
        if (name_len >= MAX_NAME_LEN) {name_len = MAX_NAME_LEN - 1;}
        memcpy(name, name_start, (size_t)name_len);
        name[name_len] = '\0';

        /* qty 與 unit_cost */
        int qty = atoi(p2 + 3);//atoi :從給定的指標開始往後讀取數字 遇到不是數字就停止
        int unit_cost = atoi(p3 + 3);

        Product *prod = use_in_import_product(s, pid, name);
        append_batch(prod, s->next_batch_id++, qty, unit_cost);
        count++;
    }

    fclose(fp);
    printf("OK IMPORT %d\n", count);
}
/*step1c  PRICE <pid> <price>*/
void cmd_price(Store *s, const char *pid, int price) {
    Product *p = find_product(s, pid);
    if (p == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }
    p->price = price;
    printf("OK PRICE %s %d\n", p->pid, p->price);
}

/* QUERY <pid> */
void cmd_query(Store *s, const char *pid) {
    Product *p = find_product(s, pid);
    if (p == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    int stock = 0;
    for (Batch *b = p->head; b != NULL; b = b->next) {
        stock += b->qty;
    }

    if (p->price == -1) {
        printf("QUERY %s %s price=none stock=%d\n", p->pid, p->name, stock);
    } else {
        printf("QUERY %s %s price=%d stock=%d\n", p->pid, p->name, p->price, stock);
    }

    for (Batch *b = p->head; b != NULL; b = b->next) {
        printf("  #%d qty=%d cost=%d\n", b->id, b->qty, b->unit_cost);
    }
}

/* REPORT */
void cmd_report(const Store *s) {
    printf("REPORT\n");
    for (Product *p = s->products; p != NULL; p = p->next) {
        int stock = 0;
        int value = 0;
        for (Batch *b = p->head; b != NULL; b = b->next) {
            stock += b->qty;
            value += b->qty * b->unit_cost;
        }
        if (stock > 0) {
            printf("  %s stock=%d value=%d\n", p->pid, stock, value);
        }
    }
    int profit = s->revenue - s->cogs - s->gift_cost;
    printf("REVENUE %d\n", s->revenue);
    printf("COGS %d\n", s->cogs);
    printf("GIFTCOST %d\n", s->gift_cost);
    printf("PROFIT %d\n", profit);
}

/* step2輔助函式：找開啟中的購物車 */
static Cart *find_active_cart(Store *s, const char *cid) {
    for (int i = 0; i < MAX_CARTS; i++) {
        if (s->carts[i].active && strcmp(s->carts[i].cid, cid) == 0) {
            return &s->carts[i];
        }
    }
    return NULL;
}

/* 輔助函式：計算商品總庫存 */
static int get_product_stock(const Product *p) {
    int stock = 0;
    for (const Batch *b = p->head; b != NULL; b = b->next) {
        stock += b->qty;
    }
    return stock;
}

/* 輔助函式：FIFO 扣除商品數量 qty，並回傳這批貨的總成本，扣完的批次立刻 free */
static int take_fifo(Product *p, int qty) {
    int need = qty;
    int cost = 0;
    while (need > 0 && p->head != NULL) {
        Batch *b = p->head;
        int take = (b->qty < need) ? b->qty : need;
        cost += take * b->unit_cost;
        b->qty -= take;
        need -= take;

        if (b->qty == 0) {
            p->head = b->next;
            if (p->head == NULL) {
                p->tail = NULL; /* 最後一顆批次也用光了，tail 必須歸 NULL */
            }
            free(b);
        }
    }
    return cost;
}

/* CART <cid> */
void cmd_cart(Store *s, const char *cid) {
    for (int i = 0; i < MAX_CARTS; i++) {
        if (!s->carts[i].active) {
            s->carts[i].active = 1;
            strcpy(s->carts[i].cid, cid);
            s->carts[i].item_count = 0;
            printf("OK CART %s\n", cid);
            return;
        }
    }
}

/* ADD <cid> <pid> <qty> */
void cmd_add(Store *s, const char *cid, const char *pid, int qty) {
    Cart *c = find_active_cart(s, cid);
    if (c == NULL) {
        printf("ERR NO_CART\n");
        return;
    }
    Product *p = find_product(s, pid);
    if (p == NULL) {
        printf("ERR NO_PRODUCT\n");
        return;
    }

    int idx = -1;
    for (int i = 0; i < c->item_count; i++) {
        if (strcmp(c->items[i].pid, pid) == 0) {
            idx = i;
            break;
        }
    }

    if (idx >= 0) {
        c->items[idx].qty += qty;
    } else {
        idx = c->item_count++;
        strcpy(c->items[idx].pid, pid);
        c->items[idx].qty = qty;
    }
    printf("OK ADD %s %s %d\n", cid, pid, c->items[idx].qty);
}

/* CHECKOUT <cid> */
void cmd_checkout(Store *s, const char *cid) {
    Cart *c = find_active_cart(s, cid);
    if (c == NULL) {
        printf("ERR NO_CART\n");
        return;
    }

    /* 依 pid ASCII 順序排序購物車內品項 */
    for (int i = 0; i < c->item_count - 1; i++) {
        for (int j = i + 1; j < c->item_count; j++) {
            if (strcmp(c->items[i].pid, c->items[j].pid) > 0) {
                CartItem tmp = c->items[i];
                c->items[i] = c->items[j];
                c->items[j] = tmp;
            }
        }
    }

    /* 階段 1：檢查價格與庫存 (先檢查完，不可先扣庫存) */
    for (int i = 0; i < c->item_count; i++) {
        Product *p = find_product(s, c->items[i].pid);
        if (p == NULL || p->price == -1) {
            printf("ERR NO_PRICE\n");
            c->active = 0;
            return;
        }
        if (get_product_stock(p) < c->items[i].qty) {
            printf("ERR INSUFFICIENT %s\n", p->pid);
            c->active = 0;
            return;
        }
    }

    /* 階段 2 & 3：檢查是否觸發促銷、計價與 FIFO 扣庫存 */
    int promo_triggered = 0;
    if (s->promo.active) {
        for (int i = 0; i < c->item_count; i++) {
            if (strcmp(c->items[i].pid, s->promo.pid_a) == 0 &&
                c->items[i].qty >= s->promo.min_qty) {
                promo_triggered = 1;
                break;
            }
        }
    }

    int total = 0;
    int cost = 0;
    int subtotals[MAX_PRODUCTS];
    int percents[MAX_PRODUCTS];

    for (int i = 0; i < c->item_count; i++) {
        Product *p = find_product(s, c->items[i].pid);
        int P = 100;
        if (promo_triggered && strcmp(p->pid, s->promo.pid_b) == 0) {
            P = s->promo.percent;
        }
        percents[i] = P;
        subtotals[i] = (p->price * c->items[i].qty * P + 50) / 100;
        total += subtotals[i];
        cost += take_fifo(p, c->items[i].qty);
    }
    /* 階段 4：贈品 (Step 4 會補在這裡)  (每滿 1000 元送 1 件，每次重新挑選) */
    int gifts_earned = total / 1000;
    int gifts_given = 0;
    int gift_cost = 0;

    /* 記錄每次送出的贈品 (假設單筆消費贈品數開大一點或動態記錄，這裡用固定陣列足夠一般測試) */
    char gift_pids[1000][MAX_ID_LEN];
    int gift_costs[1000];

    for (int g = 0; g < gifts_earned; g++) {
        Product *best = NULL;
        int best_diff = 0;

        for (Product *p = s->products; p != NULL; p = p->next) {
            if (p->price != -1 && p->head != NULL) {
                int diff = p->price - p->head->unit_cost;
                if (best == NULL || diff < best_diff) {
                    best = p;
                    best_diff = diff;
                }
            }
        }

        if (best == NULL) {
            break; /* 已經沒有可送的商品，停止發放 */
        }

        int gc = take_fifo(best, 1);
        gift_cost += gc;
        if (gifts_given < 1000) {
            strcpy(gift_pids[gifts_given], best->pid);
            gift_costs[gifts_given] = gc;
        }
        gifts_given++;
    }

    /* 階段 5：更新累計帳目、關閉購物車並印收據 */
    s->revenue += total;
    s->cogs += cost;
    s->gift_cost += gift_cost;
    c->active = 0;

    printf("RECEIPT %s\n", cid);
    for (int i = 0; i < c->item_count; i++) {
        Product *p = find_product(s, c->items[i].pid);
        if (percents[i] < 100) {
            printf("  %s x%d @%d *%d%% = %d\n",
                   p->pid, c->items[i].qty, p->price, percents[i], subtotals[i]);
        } else {
            printf("  %s x%d @%d = %d\n",
                   p->pid, c->items[i].qty, p->price, subtotals[i]);
        }
    }
    printf("TOTAL %d\n", total);
    printf("COST %d\n", cost);

    if (gifts_given == 0) {
        printf("GIFT none\n");
    } else {
        for (int i = 0; i < gifts_given && i < 1000; i++) {
            printf("GIFT %s @%d\n", gift_pids[i], gift_costs[i]);
        }
    }
    if (gifts_earned > gifts_given) {
        printf("GIFT_SHORT %d\n", gifts_earned - gifts_given);
    }

    printf("PROFIT %d\n", total - cost - gift_cost);
}
/*step3 PROMO <A> <N> <B> <P> */
void cmd_promo(Store *s, const char *pid_a, int min_qty, const char *pid_b, int percent) {
    s->promo.active = 1;
    strcpy(s->promo.pid_a, pid_a);
    s->promo.min_qty = min_qty;
    strcpy(s->promo.pid_b, pid_b);
    s->promo.percent = percent;
    printf("OK PROMO\n");
}
/*step5*//* SAVE <file> */
void cmd_save(const Store *s, const char *filename) {
    FILE *fp = fopen(filename, "w");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return;
    }

    /* 計算商品數與剩餘批次總數 */
    int product_count = 0;
    int batch_count = 0;
    for (const Product *p = s->products; p != NULL; p = p->next) {
        product_count++;
        for (const Batch *b = p->head; b != NULL; b = b->next) {
            if (b->qty > 0) {
                batch_count++;
            }
        }
    }

    /* 1. NEXT_BATCH */
    fprintf(fp, "NEXT_BATCH %d\n", s->next_batch_id);

    /* 2. PRODUCTS */
    fprintf(fp, "PRODUCTS %d\n", product_count);
    for (const Product *p = s->products; p != NULL; p = p->next) {
        fprintf(fp, "%s %d\n", p->pid, p->price);
        fprintf(fp, "%s\n", p->name);
    }

    /* 3. PROMO */
    if (s->promo.active) {
        fprintf(fp, "PROMO 1\n");
        fprintf(fp, "%s %d %s %d\n",
                s->promo.pid_a, s->promo.min_qty, s->promo.pid_b, s->promo.percent);
    } else {
        fprintf(fp, "PROMO 0\n");
    }

    /* 4. TOTALS */
    fprintf(fp, "TOTALS %d %d %d\n", s->revenue, s->cogs, s->gift_cost);

    /* 5. BATCHES */
    fprintf(fp, "BATCHES %d\n", batch_count);
    for (const Product *p = s->products; p != NULL; p = p->next) {
        for (const Batch *b = p->head; b != NULL; b = b->next) {
            if (b->qty > 0) {
                fprintf(fp, "%s %d %d %d\n", p->pid, b->id, b->qty, b->unit_cost);
            }
        }
    }

    fclose(fp);
    printf("OK SAVE\n");
}

/* LOAD <file> */
void cmd_load(Store *s, const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("ERR FILE_OPEN\n");
        return; /* 開檔失敗：保留原本資料與購物車不變 */
    }

    /* 開檔成功後，清空舊資料並關閉所有購物車 */
    store_free(s);
    store_init(s);

    char buf[256];

    /* 1. NEXT_BATCH */
    if (fgets(buf, sizeof(buf), fp) != NULL) {
        sscanf(buf, "NEXT_BATCH %d", &s->next_batch_id);
    }

    /* 2. PRODUCTS */
    int product_count = 0;
    if (fgets(buf, sizeof(buf), fp) != NULL) {
        sscanf(buf, "PRODUCTS %d", &product_count);
    }
    for (int i = 0; i < product_count; i++) {
        char pid[MAX_ID_LEN];
        int price = -1;
        if (fgets(buf, sizeof(buf), fp) != NULL) {
            sscanf(buf, "%15s %d", pid, &price);
        }
        char name[MAX_NAME_LEN];
        name[0] = '\0';
        if (fgets(buf, sizeof(buf), fp) != NULL) {
            buf[strcspn(buf, "\r\n")] = '\0';
            strncpy(name, buf, MAX_NAME_LEN - 1);
            name[MAX_NAME_LEN - 1] = '\0';
        }
        Product *p = use_in_import_product(s, pid, name);
        p->price = price;
    }

    /* 3. PROMO */
    int promo_count = 0;
    if (fgets(buf, sizeof(buf), fp) != NULL) {
        sscanf(buf, "PROMO %d", &promo_count);
    }
    if (promo_count == 1 && fgets(buf, sizeof(buf), fp) != NULL) {
        s->promo.active = 1;
        sscanf(buf, "%15s %d %15s %d",
               s->promo.pid_a, &s->promo.min_qty, s->promo.pid_b, &s->promo.percent);
    }

    /* 4. TOTALS */
    if (fgets(buf, sizeof(buf), fp) != NULL) {
        sscanf(buf, "TOTALS %d %d %d", &s->revenue, &s->cogs, &s->gift_cost);
    }

    /* 5. BATCHES */
    int batch_count = 0;
    if (fgets(buf, sizeof(buf), fp) != NULL) {
        sscanf(buf, "BATCHES %d", &batch_count);
    }
    for (int i = 0; i < batch_count; i++) {
        char pid[MAX_ID_LEN];
        int bid, qty, cost;
        if (fgets(buf, sizeof(buf), fp) != NULL) {
            if (sscanf(buf, "%15s %d %d %d", pid, &bid, &qty, &cost) == 4) {
                Product *p = find_product(s, pid);
                if (p != NULL) {
                    append_batch(p, bid, qty, cost);
                }
            }
        }
    }

    fclose(fp);
    printf("OK LOAD\n");
}


