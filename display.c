#include "display.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* ── table layout ───────────────────────────────────────────────────── */

/* | # | Date       | Type   |       Amount |      Balance | Account  | Description          | */
#define SEP \
  "+-----+------------+--------+--------------+--------------+----------+----------------------+"

static void print_header(void)
{
    puts(SEP);
    printf("| %-3s | %-10s | %-6s | %12s | %12s | %-8s | %-20s |\n",
           "#", "Date", "Type", "Amount (Rs)", "Balance (Rs)",
           "Account", "Description");
    puts(SEP);
}

static void print_row(int idx, const Transaction *t)
{
    char bal[16];
    if (t->balance < 0)
        snprintf(bal, sizeof(bal), "%12s", "N/A");
    else
        snprintf(bal, sizeof(bal), "%12.2f", t->balance);

    printf("| %-3d | %-10s | %-6s | %12.2f | %s | %-8.8s | %-20.20s |\n",
           idx,
           t->date,
           t->type,
           t->amount,
           bal,
           t->account[0] ? t->account : "N/A",
           t->description[0] ? t->description : "-");
}

/* ── public functions ───────────────────────────────────────────────── */

void print_transaction_table(const Transaction *txns, int n)
{
    if (n == 0) { puts("No transactions recorded yet."); return; }
    print_header();
    for (int i = 0; i < n; i++)
        print_row(i + 1, &txns[i]);
    puts(SEP);
    printf("  %d record(s)\n", n);
}

void print_summary(const Transaction *txns, int n)
{
    double credits = 0, debits = 0;
    int nc = 0, nd = 0;
    for (int i = 0; i < n; i++) {
        if (txns[i].type[0] == 'C') { credits += txns[i].amount; nc++; }
        else                         { debits  += txns[i].amount; nd++; }
    }
    printf("\n");
    puts("  ╔══════════════════════════════╗");
    puts("  ║         SUMMARY              ║");
    puts("  ╠══════════════════════════════╣");
    printf("  ║  Total records   : %-9d ║\n", n);
    printf("  ║  Credits (%4d)  : %9.2f ║\n", nc, credits);
    printf("  ║  Debits  (%4d)  : %9.2f ║\n", nd, debits);
    puts("  ╠══════════════════════════════╣");
    printf("  ║  Net balance     : %9.2f ║\n", credits - debits);
    puts("  ╚══════════════════════════════╝");
}

/* Compare two dates in DD-MM-YYYY format.
   Converts to YYYY-MM-DD so strcmp gives chronological order. */
static int cmp_date(const char *a, const char *b)
{
    /* require exactly DD-MM-YYYY (10 chars) */
    if (strlen(a) != 10 || strlen(b) != 10)
        return strcmp(a, b);

    char ca[12], cb[12];
    /* a = "DD-MM-YYYY"  →  ca = "YYYY-MM-DD" */
    snprintf(ca, sizeof(ca), "%.4s-%.2s-%.2s", a + 6, a + 3, a);
    snprintf(cb, sizeof(cb), "%.4s-%.2s-%.2s", b + 6, b + 3, b);
    return strcmp(ca, cb);
}

void filter_by_date(const Transaction *txns, int n,
                    const char *from, const char *to)
{
    print_header();
    int found = 0;
    for (int i = 0; i < n; i++) {
        if (cmp_date(txns[i].date, from) >= 0 &&
            cmp_date(txns[i].date, to)   <= 0) {
            print_row(++found, &txns[i]);
        }
    }
    puts(SEP);
    if (found == 0) puts("  No transactions in this date range.");
    else printf("  %d record(s) found.\n", found);
}

void filter_by_amount(const Transaction *txns, int n,
                      double min_amt, double max_amt)
{
    print_header();
    int found = 0;
    for (int i = 0; i < n; i++) {
        if (txns[i].amount >= min_amt && txns[i].amount <= max_amt)
            print_row(++found, &txns[i]);
    }
    puts(SEP);
    if (found == 0) puts("  No transactions in this amount range.");
    else printf("  %d record(s) found.\n", found);
}
