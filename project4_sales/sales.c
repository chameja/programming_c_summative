/* sales.c - sales transaction logic */
#include "sales.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- Helpers ---- */

void copy_text(char *dst, size_t size, const char *src) {
    size_t len = strlen(src);
    if (len >= size) len = size - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
}

int str_icmp(const char *a, const char *b) {
    while (*a && *b) {
        int ca = tolower((unsigned char)*a), cb = tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++; b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

int str_icontains(const char *haystack, const char *needle) {
    size_t n = strlen(needle);
    if (n == 0) return 1;
    for (; *haystack; haystack++) {
        size_t i = 0;
        while (i < n && haystack[i] &&
               tolower((unsigned char)haystack[i]) == tolower((unsigned char)needle[i]))
            i++;
        if (i == n) return 1;
    }
    return 0;
}

/* Text must not be blank or contain '|' */
int is_valid_text(const char *s) {
    int visible = 0;
    for (; *s; s++) {
        if (*s == '|') return 0;
        if (!isspace((unsigned char)*s)) visible = 1;
    }
    return visible;
}

/* Check a YYYY-MM-DD date (handles leap years) */
int is_valid_date(const char *d) {
    if (strlen(d) != 10 || d[4] != '-' || d[7] != '-') return 0;
    for (int i = 0; i < 10; i++)
        if (i != 4 && i != 7 && !isdigit((unsigned char)d[i])) return 0;

    int y = atoi(d), m = atoi(d + 5), day = atoi(d + 8);
    static const int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (y < 1900 || y > 2100 || m < 1 || m > 12 || day < 1) return 0;
    int max = days[m - 1];
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) max = 29;
    return day <= max;
}

const char *status_message(Status s) {
    switch (s) {
        case OK:            return "Success";
        case ERR_MEMORY:    return "Memory allocation failed";
        case ERR_DUPLICATE: return "Transaction ID already exists";
        case ERR_NOT_FOUND: return "Transaction not found";
        case ERR_INVALID:   return "Invalid transaction data";
        case ERR_FILE:      return "File access error";
        case ERR_EMPTY:     return "No transactions recorded";
    }
    return "Unknown error";
}

/* ---- List ---- */

void list_init(TransactionList *list) {
    list->items = NULL;
    list->count = 0;
    list->capacity = 0;
}

void list_free(TransactionList *list) {
    free(list->items);
    list_init(list);
}

/* Make room for one more (malloc first, then realloc) */
static Status ensure_capacity(TransactionList *list) {
    if (list->count < list->capacity) return OK;

    if (list->items == NULL) {
        list->items = malloc(INITIAL_CAPACITY * sizeof *list->items);
        if (list->items == NULL) return ERR_MEMORY;
        list->capacity = INITIAL_CAPACITY;
        return OK;
    }
    int newCap = list->capacity * 2;
    Transaction *tmp = realloc(list->items, (size_t)newCap * sizeof *tmp);
    if (tmp == NULL) return ERR_MEMORY;
    list->items = tmp;
    list->capacity = newCap;
    return OK;
}

/* ---- CRUD ---- */

int find_index_by_id(const TransactionList *list, int id) {
    for (int i = 0; i < list->count; i++)
        if (list->items[i].id == id) return i;
    return -1;
}

Status transaction_validate(const Transaction *t) {
    if (t->id <= 0 || t->quantity <= 0 || !(t->unitPrice > 0) || !isfinite(t->unitPrice) ||
        !is_valid_text(t->product) || !is_valid_date(t->date))
        return ERR_INVALID;
    return OK;
}

/* Add a transaction */
Status transaction_add(TransactionList *list, const Transaction *t) {
    Status st = transaction_validate(t);
    if (st != OK) return st;
    if (find_index_by_id(list, t->id) >= 0) return ERR_DUPLICATE;
    if ((st = ensure_capacity(list)) != OK) return st;

    Transaction *dst = list->items + list->count;
    *dst = *t;
    dst->total = dst->quantity * dst->unitPrice;
    list->count++;
    return OK;
}

/* Update a transaction (ID stays the same) */
Status transaction_update(TransactionList *list, int id, const Transaction *updated) {
    int idx = find_index_by_id(list, id);
    if (idx < 0) return ERR_NOT_FOUND;
    Transaction tmp = *updated;
    tmp.id = id;
    Status st = transaction_validate(&tmp);
    if (st != OK) return st;
    tmp.total = tmp.quantity * tmp.unitPrice;
    list->items[idx] = tmp;
    return OK;
}

Status transaction_delete(TransactionList *list, int id) {
    int idx = find_index_by_id(list, id);
    if (idx < 0) return ERR_NOT_FOUND;
    memmove(&list->items[idx], &list->items[idx + 1],
            (size_t)(list->count - idx - 1) * sizeof *list->items);
    list->count--;
    return OK;
}

/* ---- Calculations ---- */

double calc_total_revenue(const TransactionList *list) {
    double sum = 0;
    for (const Transaction *p = list->items; p < list->items + list->count; p++)
        sum += p->total;
    return sum;
}

double calc_average_value(const TransactionList *list) {
    return list->count > 0 ? calc_total_revenue(list) / list->count : 0.0;
}

const Transaction *find_highest(const TransactionList *list) {
    const Transaction *best = NULL;
    for (const Transaction *p = list->items; p < list->items + list->count; p++)
        if (best == NULL || p->total > best->total) best = p;
    return best;
}

const Transaction *find_lowest(const TransactionList *list) {
    const Transaction *low = NULL;
    for (const Transaction *p = list->items; p < list->items + list->count; p++)
        if (low == NULL || p->total < low->total) low = p;
    return low;
}

long calc_total_units(const TransactionList *list) {
    long units = 0;
    for (const Transaction *p = list->items; p < list->items + list->count; p++)
        units += p->quantity;
    return units;
}

double calc_product_revenue(const TransactionList *list, const char *product) {
    double sum = 0;
    for (const Transaction *p = list->items; p < list->items + list->count; p++)
        if (str_icmp(p->product, product) == 0) sum += p->total;
    return sum;
}

/* ---- Sales operations ---- */

void op_total_revenue(const TransactionList *list) {
    printf("Total revenue: %.2f\n", calc_total_revenue(list));
}

void op_average_value(const TransactionList *list) {
    printf("Average transaction value: %.2f\n", calc_average_value(list));
}

void op_highest(const TransactionList *list) {
    const Transaction *t = find_highest(list);
    printf("Highest-value transaction:\n");
    print_header();
    print_transaction(t);
}

void op_lowest(const TransactionList *list) {
    const Transaction *t = find_lowest(list);
    printf("Lowest-value transaction:\n");
    print_header();
    print_transaction(t);
}

void op_total_units(const TransactionList *list) {
    printf("Total units sold: %ld\n", calc_total_units(list));
}

/* Run the chosen operation through its function pointer */
void process_sales(const TransactionList *list, SalesOperation op) {
    if (op == NULL) return;
    if (list->count == 0) {
        printf("No transactions recorded - nothing to process.\n");
        return;
    }
    op(list);
}

/* ---- Filter and count (callbacks) ---- */

/* Call visit() on each match. Returns the number of matches. */
int filter_transactions(const TransactionList *list, TransactionPredicate pred,
                        const void *ctx, TransactionVisitor visit) {
    int matches = 0;
    for (const Transaction *p = list->items; p < list->items + list->count; p++) {
        if (pred(p, ctx)) {
            matches++;
            if (visit) visit(p);
        }
    }
    return matches;
}

int count_transactions(const TransactionList *list, TransactionPredicate pred, const void *ctx) {
    return filter_transactions(list, pred, ctx, NULL);
}

int pred_amount_above(const Transaction *t, const void *ctx) {
    return t->total > *(const double *)ctx;
}

int pred_amount_between(const Transaction *t, const void *ctx) {
    const double *range = ctx;
    return t->total >= range[0] - 0.005 && t->total <= range[1] + 0.005;
}

int pred_product_matches(const Transaction *t, const void *ctx) {
    return str_icontains(t->product, (const char *)ctx);
}

int pred_quantity_at_least(const Transaction *t, const void *ctx) {
    return t->quantity >= *(const int *)ctx;
}

/* ---- Sort (insertion sort) ---- */

int cmp_by_id(const Transaction *a, const Transaction *b) {
    return (a->id > b->id) - (a->id < b->id);
}

int cmp_by_product(const Transaction *a, const Transaction *b) {
    int r = str_icmp(a->product, b->product);
    return r != 0 ? r : cmp_by_id(a, b);
}

int cmp_by_amount(const Transaction *a, const Transaction *b) {
    return (a->total > b->total) - (a->total < b->total);
}

void sort_transactions(TransactionList *list, TransactionCompare cmp, int descending) {
    for (int i = 1; i < list->count; i++) {
        Transaction key = list->items[i];
        int j = i - 1;
        while (j >= 0) {
            int r = cmp(&list->items[j], &key);
            if (descending) r = -r;
            if (r <= 0) break;
            list->items[j + 1] = list->items[j];
            j--;
        }
        list->items[j + 1] = key;
    }
}

/* ---- Display and report ---- */

void print_header(void) {
    printf("%-6s %-22s %8s %11s %12s %-10s\n", "ID", "Product", "Qty", "Unit price", "Total", "Date");
    printf("-------------------------------------------------------------------------\n");
}

void print_transaction(const Transaction *t) {
    if (t == NULL) return;
    printf("%-6d %-22.22s %8d %11.2f %12.2f %-10s\n",
           t->id, t->product, t->quantity, t->unitPrice, t->total, t->date);
}

void display_all(const TransactionList *list) {
    if (list->count == 0) {
        printf("No transactions recorded.\n");
        return;
    }
    print_header();
    for (int i = 0; i < list->count; i++) print_transaction(&list->items[i]);
    printf("Total: %d transaction(s)\n", list->count);
}

void generate_report(const TransactionList *list, const char *product) {
    printf("\n================ SALES REPORT ================\n");
    if (list->count == 0) {
        printf("No transactions recorded - report is empty.\n");
        printf("==============================================\n");
        return;
    }
    const Transaction *hi = find_highest(list), *lo = find_lowest(list);
    printf("Total number of transactions : %d\n", list->count);
    printf("Total revenue                : %.2f\n", calc_total_revenue(list));
    printf("Average transaction value    : %.2f\n", calc_average_value(list));
    printf("Highest transaction value    : %.2f (ID %d, %s)\n", hi->total, hi->id, hi->product);
    printf("Lowest transaction value     : %.2f (ID %d, %s)\n", lo->total, lo->id, lo->product);
    printf("Total quantity sold          : %ld\n", calc_total_units(list));
    if (product != NULL && *product) {
        int n = 0;
        for (int i = 0; i < list->count; i++)
            if (str_icmp(list->items[i].product, product) == 0) n++;
        if (n == 0)
            printf("Revenue for '%s' : no sales recorded\n", product);
        else
            printf("Revenue for '%s' : %.2f (%d transaction(s))\n", product,
                   calc_product_revenue(list, product), n);
    }
    printf("==============================================\n");
}

/* ---- Files: id|product|quantity|unitPrice|date ---- */

Status save_transactions(const TransactionList *list, const char *path) {
    char tmpPath[512];
    snprintf(tmpPath, sizeof tmpPath, "%s.tmp", path);
    FILE *fp = fopen(tmpPath, "w");
    if (fp == NULL) {
        fprintf(stderr, "Cannot open '%s' for writing: %s\n", tmpPath, strerror(errno));
        return ERR_FILE;
    }
    for (int i = 0; i < list->count; i++) {
        const Transaction *t = &list->items[i];
        fprintf(fp, "%d|%s|%d|%.2f|%s\n", t->id, t->product, t->quantity, t->unitPrice, t->date);
    }
    int failed = ferror(fp);
    if (fclose(fp) != 0) failed = 1;
    if (failed || rename(tmpPath, path) != 0) {
        fprintf(stderr, "Error writing '%s': %s\n", path, strerror(errno));
        remove(tmpPath);
        return ERR_FILE;
    }
    return OK;
}

/* Load transactions. Bad lines are skipped. */
Status load_transactions(TransactionList *list, const char *path) {
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        if (errno == ENOENT) return ERR_NOT_FOUND;
        fprintf(stderr, "Cannot open '%s': %s\n", path, strerror(errno));
        return ERR_FILE;
    }
    char line[256];
    int lineNo = 0;
    while (fgets(line, sizeof line, fp)) {
        lineNo++;
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;

        Transaction t = {0};
        char product[PRODUCT_LEN + 1], date[DATE_LEN + 1];
        int consumed = 0;
        if (sscanf(line, "%d|%49[^|]|%d|%lf|%10[^|\n]%n",
                   &t.id, product, &t.quantity, &t.unitPrice, date, &consumed) != 5 ||
            line[consumed] != '\0') {
            fprintf(stderr, "Line %d: malformed record skipped\n", lineNo);
            continue;
        }
        copy_text(t.product, sizeof t.product, product);
        copy_text(t.date, sizeof t.date, date);
        Status st = transaction_add(list, &t);
        if (st == ERR_MEMORY) { fclose(fp); return ERR_MEMORY; }
        if (st != OK) fprintf(stderr, "Line %d: skipped (%s)\n", lineNo, status_message(st));
    }
    int readErr = ferror(fp);
    fclose(fp);
    return readErr ? ERR_FILE : OK;
}
