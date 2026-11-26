/*
 * main.c - menu-driven interface for the Sales Transaction Processing
 *          and Analysis System.
 *
 * Build: make        Run: ./sales_system [datafile]
 */
#include "sales.h"

#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ======================================================================
 * Input helpers (all input is read as lines and validated)
 * ==================================================================== */

static int read_line(const char *prompt, char *buf, size_t size) {
    if (prompt) printf("%s", prompt);
    fflush(stdout);
    if (fgets(buf, (int)size, stdin) == NULL) return 0;
    size_t len = strcspn(buf, "\n");
    if (buf[len] != '\n' && !feof(stdin)) {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {}
    }
    buf[len] = '\0';
    return 1;
}

static void require_input(int ok) {
    if (!ok) {
        printf("\nEnd of input - exiting.\n");
        exit(EXIT_SUCCESS);
    }
}

static int read_int(const char *prompt, int min, int max) {
    char buf[64];
    for (;;) {
        require_input(read_line(prompt, buf, sizeof buf));
        char *end;
        long v = strtol(buf, &end, 10);
        while (*end == ' ') end++;
        if (end != buf && *end == '\0' && v >= min && v <= max) return (int)v;
        printf("  Invalid input. Enter a whole number between %d and %d.\n", min, max);
    }
}

static double read_double(const char *prompt, double min, double max) {
    char buf[64];
    for (;;) {
        require_input(read_line(prompt, buf, sizeof buf));
        char *end;
        double v = strtod(buf, &end);
        while (*end == ' ') end++;
        if (end != buf && *end == '\0' && v >= min && v <= max) return v;
        printf("  Invalid input. Enter a number between %.2f and %.2f.\n", min, max);
    }
}

static void read_text(const char *prompt, char *buf, size_t size) {
    for (;;) {
        require_input(read_line(prompt, buf, size));
        if (is_valid_text(buf)) return;
        printf("  Invalid input. Text must not be empty or contain '|'.\n");
    }
}

/* Read a date; an empty line means today. */
static void read_date(const char *prompt, char *buf, size_t size) {
    for (;;) {
        require_input(read_line(prompt, buf, size));
        if (buf[0] == '\0') {
            time_t now = time(NULL);
            strftime(buf, size, "%Y-%m-%d", localtime(&now));
            return;
        }
        if (is_valid_date(buf)) return;
        printf("  Invalid date. Use YYYY-MM-DD (e.g. 2026-11-26).\n");
    }
}

static int confirm(const char *prompt) {
    char buf[16];
    require_input(read_line(prompt, buf, sizeof buf));
    return buf[0] == 'y' || buf[0] == 'Y';
}

/* Fill product, quantity, price and date. */
static void prompt_details(Transaction *t) {
    read_text("Product name: ", t->product, sizeof t->product);
    t->quantity = read_int("Quantity sold (1-1000000): ", 1, 1000000);
    t->unitPrice = read_double("Unit price (0.01-10000000): ", 0.01, 10000000);
    read_date("Transaction date YYYY-MM-DD [Enter = today]: ", t->date, sizeof t->date);
}

/* ======================================================================
 * Menu actions
 * ==================================================================== */

static void action_add(TransactionList *list) {
    Transaction t = {0};
    printf("\n--- Add New Transaction ---\n");
    for (;;) {
        t.id = read_int("Transaction ID (1-99999999): ", 1, 99999999);
        if (find_index_by_id(list, t.id) < 0) break;
        printf("  Error: transaction ID %d already exists.\n", t.id);
    }
    prompt_details(&t);
    Status st = transaction_add(list, &t);
    if (st == OK) printf("Transaction %d added. Total = %.2f\n", t.id, t.quantity * t.unitPrice);
    else printf("Error: %s.\n", status_message(st));
}

static void action_update(TransactionList *list) {
    if (list->count == 0) { printf("No transactions recorded.\n"); return; }
    int id = read_int("Transaction ID to update: ", 1, 99999999);
    int idx = find_index_by_id(list, id);
    if (idx < 0) { printf("Error: transaction %d does not exist.\n", id); return; }

    print_header();
    print_transaction(&list->items[idx]);
    Transaction t = list->items[idx];
    printf("Enter the new values:\n");
    prompt_details(&t);
    Status st = transaction_update(list, id, &t);
    printf(st == OK ? "Transaction %d updated.\n" : "Error updating %d.\n", id);
}

static void action_delete(TransactionList *list) {
    if (list->count == 0) { printf("No transactions recorded.\n"); return; }
    int id = read_int("Transaction ID to delete: ", 1, 99999999);
    int idx = find_index_by_id(list, id);
    if (idx < 0) { printf("Error: transaction %d does not exist.\n", id); return; }
    print_header();
    print_transaction(&list->items[idx]);
    if (!confirm("Delete this transaction? (y/N): ")) { printf("Cancelled.\n"); return; }
    transaction_delete(list, id);
    printf("Transaction %d deleted.\n", id);
}

/* Menu of sales operations, each stored as a function pointer. */
static void action_process(const TransactionList *list) {
    static const struct { const char *label; SalesOperation fn; } ops[] = {
        { "Calculate total revenue",            op_total_revenue },
        { "Calculate average transaction value", op_average_value },
        { "Identify highest-value transaction", op_highest },
        { "Identify lowest-value transaction",  op_lowest },
        { "Calculate total units sold",         op_total_units },
    };
    const int n = (int)(sizeof ops / sizeof ops[0]);
    printf("\n--- Process Sales Data ---\n");
    for (int i = 0; i < n; i++) printf(" %d. %s\n", i + 1, ops[i].label);
    int choice = read_int("Choice: ", 1, n);

    SalesOperation selected = ops[choice - 1].fn;   /* chosen at runtime */
    printf("[function pointer -> %s]\n", ops[choice - 1].label);
    process_sales(list, selected);
}

/* Prints a header once, then rows: used as the visitor callback. */
static int g_headerPrinted;
static void visit_print(const Transaction *t) {
    if (!g_headerPrinted) { print_header(); g_headerPrinted = 1; }
    print_transaction(t);
}

static void run_filter(const TransactionList *list, TransactionPredicate pred, const void *ctx) {
    g_headerPrinted = 0;
    int n = filter_transactions(list, pred, ctx, visit_print);
    if (n == 0) printf("No matching transactions found.\n");
    else printf("%d matching transaction(s).\n", n);
}

static void action_filter(const TransactionList *list) {
    if (list->count == 0) { printf("No transactions recorded.\n"); return; }
    printf("\n--- Filter Transactions (Callbacks) ---\n");
    printf(" 1. Transactions above a sales amount\n");
    printf(" 2. Transactions involving a product\n");
    printf(" 3. Count transactions above an amount\n");
    printf(" 4. Count transactions with quantity of at least N\n");
    int choice = read_int("Choice: ", 1, 4);

    if (choice == 1) {
        double amount = read_double("Minimum amount (exclusive): ", 0, DBL_MAX);
        printf("[callback pred_amount_above passed to filter_transactions]\n");
        run_filter(list, pred_amount_above, &amount);
    } else if (choice == 2) {
        char product[PRODUCT_LEN];
        read_text("Product name (or part of it): ", product, sizeof product);
        printf("[callback pred_product_matches passed to filter_transactions]\n");
        run_filter(list, pred_product_matches, product);
    } else if (choice == 3) {
        double amount = read_double("Amount: ", 0, DBL_MAX);
        printf("[callback pred_amount_above passed to count_transactions]\n");
        printf("%d transaction(s) have a total above %.2f.\n",
               count_transactions(list, pred_amount_above, &amount), amount);
    } else {
        int qty = read_int("Minimum quantity: ", 1, 1000000);
        printf("[callback pred_quantity_at_least passed to count_transactions]\n");
        printf("%d transaction(s) have a quantity of at least %d.\n",
               count_transactions(list, pred_quantity_at_least, &qty), qty);
    }
}

static void action_search(const TransactionList *list) {
    if (list->count == 0) { printf("No transactions recorded.\n"); return; }
    printf("\nSearch by:\n 1. Transaction ID\n 2. Product name\n 3. Transaction amount\n");
    int choice = read_int("Choice: ", 1, 3);

    if (choice == 1) {
        int id = read_int("Transaction ID: ", 1, 99999999);
        int idx = find_index_by_id(list, id);       /* manual linear search */
        if (idx < 0) { printf("No transaction with ID %d.\n", id); return; }
        print_header();
        print_transaction(&list->items[idx]);
    } else if (choice == 2) {
        char product[PRODUCT_LEN];
        read_text("Product name (or part of it): ", product, sizeof product);
        run_filter(list, pred_product_matches, product);
    } else {
        double range[2];
        range[0] = read_double("Minimum amount: ", 0, DBL_MAX);
        range[1] = read_double("Maximum amount (same value for an exact match): ", range[0], DBL_MAX);
        run_filter(list, pred_amount_between, range);
    }
}

static void action_sort(TransactionList *list) {
    if (list->count < 2) { printf("Need at least two transactions to sort.\n"); return; }
    static const struct { const char *label; TransactionCompare cmp; } keys[] = {
        { "Transaction ID",           cmp_by_id },
        { "Product name",             cmp_by_product },
        { "Total transaction amount", cmp_by_amount },
    };
    printf("\nSort by:\n");
    for (int i = 0; i < 3; i++) printf(" %d. %s\n", i + 1, keys[i].label);
    int choice = read_int("Choice: ", 1, 3);
    int desc = read_int("Order: 1. Ascending  2. Descending: ", 1, 2) == 2;

    printf("[comparator callback passed to sort_transactions]\n");
    sort_transactions(list, keys[choice - 1].cmp, desc);
    printf("Sorted by %s (%s).\n", keys[choice - 1].label, desc ? "descending" : "ascending");
    display_all(list);
}

static void action_report(const TransactionList *list) {
    char product[PRODUCT_LEN] = "";
    if (list->count > 0)
        read_text("Product to report revenue for: ", product, sizeof product);
    generate_report(list, product);
}

static void action_save(const TransactionList *list, const char *path) {
    Status st = save_transactions(list, path);
    if (st == OK) printf("%d transaction(s) saved to '%s'.\n", list->count, path);
    else printf("Error: %s.\n", status_message(st));
}

/* Reload from disk, replacing unsaved in-memory data after confirmation. */
static void action_load(TransactionList *list, const char *path) {
    if (list->count > 0 && !confirm("Discard current in-memory transactions and reload? (y/N): ")) {
        printf("Load cancelled.\n");
        return;
    }
    TransactionList fresh;
    list_init(&fresh);
    Status st = load_transactions(&fresh, path);
    if (st != OK) {
        printf("Error: could not load '%s' (%s). Current data kept.\n", path,
               st == ERR_NOT_FOUND ? "file does not exist" : status_message(st));
        list_free(&fresh);
        return;
    }
    list_free(list);
    *list = fresh;
    printf("Loaded %d transaction(s) from '%s'.\n", list->count, path);
}

/* ======================================================================
 * Main
 * ==================================================================== */

static void print_menu(void) {
    printf("\n===== SALES TRANSACTION MANAGEMENT SYSTEM =====\n");
    printf(" 1. Add New Transaction\n");
    printf(" 2. Display All Transactions\n");
    printf(" 3. Update Transaction\n");
    printf(" 4. Delete Transaction\n");
    printf(" 5. Process Sales Data\n");
    printf(" 6. Filter Transactions (Callbacks)\n");
    printf(" 7. Search Transactions\n");
    printf(" 8. Sort Transactions\n");
    printf(" 9. Generate Sales Report\n");
    printf("10. Save Transactions\n");
    printf("11. Load Transactions\n");
    printf(" 0. Exit\n");
}

int main(int argc, char *argv[]) {
    const char *dataFile = argc > 1 ? argv[1] : DEFAULT_DATA_FILE;
    TransactionList list;
    list_init(&list);

    Status st = load_transactions(&list, dataFile);
    if (st == OK) printf("Loaded %d transaction(s) from '%s'.\n", list.count, dataFile);
    else if (st == ERR_NOT_FOUND) printf("No data file '%s' yet - starting empty.\n", dataFile);
    else {
        printf("Warning: could not load '%s' (%s).\n", dataFile, status_message(st));
        if (st == ERR_MEMORY) { list_free(&list); return EXIT_FAILURE; }
    }

    for (;;) {
        print_menu();
        switch (read_int("Select an option: ", 0, 11)) {
            case 1:  action_add(&list); break;
            case 2:  display_all(&list); break;
            case 3:  action_update(&list); break;
            case 4:  action_delete(&list); break;
            case 5:  action_process(&list); break;
            case 6:  action_filter(&list); break;
            case 7:  action_search(&list); break;
            case 8:  action_sort(&list); break;
            case 9:  action_report(&list); break;
            case 10: action_save(&list, dataFile); break;
            case 11: action_load(&list, dataFile); break;
            case 0:
                if (list.count > 0 && confirm("Save before exiting? (y/N): "))
                    action_save(&list, dataFile);
                list_free(&list);
                printf("Goodbye.\n");
                return EXIT_SUCCESS;
        }
    }
}
