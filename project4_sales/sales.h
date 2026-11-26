/*
 * sales.h - Sales Transaction Processing and Analysis System
 *
 * Demonstrates function pointers (runtime-selected sales operations) and
 * callback functions (predicates and comparators passed into generic
 * filter, count and sort routines).
 */
#ifndef SALES_H
#define SALES_H

#include <stddef.h>

#define PRODUCT_LEN      50
#define DATE_LEN         11          /* YYYY-MM-DD + NUL */
#define INITIAL_CAPACITY 4
#define DEFAULT_DATA_FILE "transactions.txt"

typedef struct {
    int    id;                       /* unique, positive */
    char   product[PRODUCT_LEN];
    int    quantity;                 /* > 0 */
    double unitPrice;                /* > 0 */
    double total;                    /* quantity * unitPrice */
    char   date[DATE_LEN];           /* YYYY-MM-DD */
} Transaction;

typedef struct {
    Transaction *items;
    int count;
    int capacity;
} TransactionList;

typedef enum { OK = 0, ERR_MEMORY, ERR_DUPLICATE, ERR_NOT_FOUND, ERR_INVALID, ERR_FILE, ERR_EMPTY } Status;

/* ---- Function pointer / callback types ---- */

/* A sales-processing operation selected at runtime from a menu table. */
typedef void (*SalesOperation)(const TransactionList *list);

/* Callback deciding whether a transaction matches; ctx carries the
 * user-supplied criterion (amount, product name, ...). */
typedef int (*TransactionPredicate)(const Transaction *t, const void *ctx);

/* Callback invoked for each transaction a filter accepts. */
typedef void (*TransactionVisitor)(const Transaction *t);

/* Callback comparing two transactions for sorting (<0, 0, >0). */
typedef int (*TransactionCompare)(const Transaction *a, const Transaction *b);

/* ---- list management ---- */
void        list_init(TransactionList *list);
void        list_free(TransactionList *list);
const char *status_message(Status s);

/* ---- CRUD ---- */
Status transaction_validate(const Transaction *t);
Status transaction_add(TransactionList *list, const Transaction *t);
Status transaction_update(TransactionList *list, int id, const Transaction *updated);
Status transaction_delete(TransactionList *list, int id);
int    find_index_by_id(const TransactionList *list, int id);

/* ---- calculations (used by operations and reports) ---- */
double calc_total_revenue(const TransactionList *list);
double calc_average_value(const TransactionList *list);      /* 0 if empty */
const Transaction *find_highest(const TransactionList *list); /* NULL if empty */
const Transaction *find_lowest(const TransactionList *list);
long   calc_total_units(const TransactionList *list);
double calc_product_revenue(const TransactionList *list, const char *product);

/* ---- operations executed through function pointers ---- */
void op_total_revenue(const TransactionList *list);
void op_average_value(const TransactionList *list);
void op_highest(const TransactionList *list);
void op_lowest(const TransactionList *list);
void op_total_units(const TransactionList *list);
void process_sales(const TransactionList *list, SalesOperation op);

/* ---- callback-driven processing ---- */
int  filter_transactions(const TransactionList *list, TransactionPredicate pred,
                         const void *ctx, TransactionVisitor visit);
int  count_transactions(const TransactionList *list, TransactionPredicate pred, const void *ctx);
int  pred_amount_above(const Transaction *t, const void *ctx);    /* ctx: double* */
int  pred_amount_between(const Transaction *t, const void *ctx);  /* ctx: double[2] */
int  pred_product_matches(const Transaction *t, const void *ctx); /* ctx: char* */
int  pred_quantity_at_least(const Transaction *t, const void *ctx); /* ctx: int* */

/* ---- sorting (manual insertion sort, comparator callback) ---- */
void sort_transactions(TransactionList *list, TransactionCompare cmp, int descending);
int  cmp_by_id(const Transaction *a, const Transaction *b);
int  cmp_by_product(const Transaction *a, const Transaction *b);
int  cmp_by_amount(const Transaction *a, const Transaction *b);

/* ---- display ---- */
void print_header(void);
void print_transaction(const Transaction *t);
void display_all(const TransactionList *list);
void generate_report(const TransactionList *list, const char *product);

/* ---- persistence ---- */
Status save_transactions(const TransactionList *list, const char *path);
Status load_transactions(TransactionList *list, const char *path);

/* ---- helpers ---- */
int  is_valid_date(const char *date);
int  is_valid_text(const char *s);
int  str_icmp(const char *a, const char *b);
int  str_icontains(const char *haystack, const char *needle);
void copy_text(char *dst, size_t size, const char *src);

#endif /* SALES_H */
