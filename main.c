#include "store.h"
#include<stdlib.h>
#include<stdio.h>
#include<string.h>

int main(void){
    Store s ;
    store_init(&s);
    char line[256];
    while(fgets( line , sizeof(line) , stdin ) !=NULL) {
        line[strcspn(line,"\r\n")] = '\0';
        char cmd [32];
        if(sscanf( line , "%31s" , cmd ) !=1 ) {
            continue ;
        }
        if (strcmp("QUIT" , cmd) ==0 ) {
                printf("BYE\n");
                break ;
            }
            /*step1b*/else if (strcmp(cmd, "IMPORT") == 0) {
            char filename[128];
            if (sscanf(line, "%*s %127s", filename) == 1) {
                cmd_import(&s, filename);
            }
        }
        /*step1c*/else if (strcmp(cmd, "PRICE") == 0) {
            char pid[MAX_ID_LEN];
            int price;
            if (sscanf(line, "%*s %15s %d", pid, &price) == 2) {
                cmd_price(&s, pid, price);
            }
        }
        else if (strcmp(cmd, "QUERY") == 0) {
            char pid[MAX_ID_LEN];
            if (sscanf(line, "%*s %15s", pid) == 1) {
                cmd_query(&s, pid);
            }
        }
        else if (strcmp(cmd, "REPORT") == 0) {
            cmd_report(&s);
        }
        /*step2*/else if (strcmp(cmd, "CART") == 0) {
            char cid[MAX_ID_LEN];
            if (sscanf(line, "%*s %15s", cid) == 1) {
                cmd_cart(&s, cid);
            }
        }
        else if (strcmp(cmd, "ADD") == 0) {
            char cid[MAX_ID_LEN], pid[MAX_ID_LEN];
            int qty;
            if (sscanf(line, "%*s %15s %15s %d", cid, pid, &qty) == 3) {
                cmd_add(&s, cid, pid, qty);
            }
        }
        else if (strcmp(cmd, "CHECKOUT") == 0) {
            char cid[MAX_ID_LEN];
            if (sscanf(line, "%*s %15s", cid) == 1) {
                cmd_checkout(&s, cid);
            }
        }
        /*step3*/else if (strcmp(cmd, "PROMO") == 0) {
            char pid_a[MAX_ID_LEN], pid_b[MAX_ID_LEN];
            int min_qty, percent;
            if (sscanf(line, "%*s %15s %d %15s %d", pid_a, &min_qty, pid_b, &percent) == 4) {
                cmd_promo(&s, pid_a, min_qty, pid_b, percent);
            }
        }
        /*step5*/else if (strcmp(cmd, "SAVE") == 0) {
            char filename[128];
            if (sscanf(line, "%*s %127s", filename) == 1) {
                cmd_save(&s, filename);
            }
        }
        else if (strcmp(cmd, "LOAD") == 0) {
            char filename[128];
            if (sscanf(line, "%*s %127s", filename) == 1) {
                cmd_load(&s, filename);
            }
        }
    }
    store_free(&s);
    return 0;

}

