# Project 4 – Sales Transaction Processing and Analysis System

```bash
make
./sales_system                   # uses transactions.txt (sample data included)
./sales_system other.txt
```

| File | Contents |
|------|----------|
| `sales.h` | `Transaction` / `TransactionList` structs, function-pointer and callback typedefs, prototypes |
| `sales.c` | storage, calculations, operations, callbacks, sorting, reports, file I/O |
| `main.c` | menu (matches the suggested menu) and validated input |
| `transactions.txt` | 7 sample transactions |

## Program structure

`Transaction { id, product, quantity, unitPrice, total, date }` is stored in `TransactionList { Transaction *items; int count; int capacity; }`.

`total` is always recalculated as `quantity × unitPrice`, both when adding or updating a transaction and when loading one. A wrong value in the file therefore can't produce a wrong total.

## Function pointers

```c
typedef void (*SalesOperation)(const TransactionList *list);
```

Menu option **5** builds a table of `{label, SalesOperation}` pairs:

- `op_total_revenue`
- `op_average_value`
- `op_highest`
- `op_lowest`
- `op_total_units`

Whichever entry the user picks is passed to `process_sales(list, op)`, which calls it through the pointer. `process_sales` also checks for an empty list once, so the individual operations don't have to. The program prints `[function pointer -> …]` as evidence of which pointer ran.

## Callback functions

```c
typedef int  (*TransactionPredicate)(const Transaction *t, const void *ctx);
typedef void (*TransactionVisitor)(const Transaction *t);
typedef int  (*TransactionCompare)(const Transaction *a, const Transaction *b);
```

- **`filter_transactions(list, pred, ctx, visit)`** calls `pred` on every record and `visit` on each match. Menu 6 uses it to filter by amount or product, and the search menu reuses it for product and amount searches.
- **`count_transactions(list, pred, ctx)`** reuses the filter with no visitor. It counts transactions above an amount, or with at least a given quantity.
- **Predicates:**
  - `pred_amount_above`
  - `pred_amount_between`
  - `pred_product_matches`
  - `pred_quantity_at_least`
- **Context argument:** each predicate reads its criterion from `ctx`, a `void *`. That is how a single filter function handles different comparisons.
- **`sort_transactions(list, cmp, descending)`** takes `cmp_by_id`, `cmp_by_product` or `cmp_by_amount` as a callback.

## Dynamic memory

- **Allocation:** the first transaction triggers a `malloc()` for 4 entries. When the array is full it doubles with `realloc()`, through a temporary pointer so a failure doesn't lose the original data.
- **Freeing:** `list_free()` runs on exit. Loading from file builds a new list and only replaces (and frees) the old one if the load succeeds.
- **Deleting:** removes a record with `memmove()`.
- **Checks:** all runs were built with AddressSanitizer and UBSan. The sample data grows the array past its initial capacity, and the sanitizers found no problems.

## Searching and sorting

- **Search (manual linear search):**
  - by exact ID
  - by product name (case-insensitive substring)
  - by amount range (for an exact amount, enter the same value as minimum and maximum)
- **Sort:** a hand-written insertion sort (stable). It sorts by ID, product (ties broken by ID) or total amount, ascending or descending. `qsort()` is not used.

## Reports and files

- **Report (menu 9):**
  - number of transactions and total revenue
  - average transaction value
  - highest and lowest transactions
  - total units sold
  - revenue for a product the user chooses
- **File format:** one `id|product|quantity|unitPrice|date` record per line.
- **Saving:** the program writes to a temporary file and then renames it.
- **Loading:** happens at startup and from menu 11. Malformed, invalid or duplicate lines are reported and skipped.

## Validation

- **IDs:** duplicate transaction IDs are rejected.
- **Quantity and price:** quantity must be at least 1, and the price must be at least 0.01 and a finite number.
- **Dates:** must be real `YYYY-MM-DD` dates, with leap years checked. Pressing Enter uses today's date.
- **Text:** must not be empty and must not contain `|`.
- **Menus:** invalid selections are rejected.
- **Empty data:** handled in every option, including avoiding division by zero in averages.
- **Files:** errors are reported with `strerror(errno)`.
