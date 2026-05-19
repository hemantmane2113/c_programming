#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "parser.h"
#include "storage.h"
#include "display.h"

/* ── input helpers ──────────────────────────────────────────────────── */

static void read_line(const char *prompt, char *buf, int n)
{
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(buf, n, stdin)) buf[0] = '\0';
    buf[strcspn(buf, "\n")] = '\0';
}

static int read_int(const char *prompt)
{
    char buf[32];
    read_line(prompt, buf, sizeof(buf));
    return atoi(buf);
}

static double read_double(const char *prompt)
{
    char buf[64];
    read_line(prompt, buf, sizeof(buf));
    return atof(buf);
}

/* ── add from SMS ───────────────────────────────────────────────────── */

static void add_from_sms(void)
{
    char sms[1024] = {0};
    read_line("Paste the bank SMS (single line):\n> ", sms, sizeof(sms));
    if (!sms[0]) { puts("Nothing entered."); return; }

    Transaction txn;
    if (!parse_sms(sms, &txn)) {
        puts("Could not recognise the SMS format.");
        puts("Tip: use option 2 to enter the transaction manually.");
        return;
    }

    printf("\n  Parsed:\n");
    printf("  Date        : %s\n", txn.date);
    printf("  Type        : %s\n", txn.type);
    printf("  Amount      : Rs. %.2f\n", txn.amount);
    printf("  Account     : %s\n", txn.account[0] ? txn.account : "N/A");
    if (txn.balance >= 0)
        printf("  Avl Balance : Rs. %.2f\n", txn.balance);
    if (txn.description[0])
        printf("  Description : %s\n", txn.description);

    char yn[8];
    read_line("\nSave? [Y/n]: ", yn, sizeof(yn));
    if (yn[0] == 'n' || yn[0] == 'N') { puts("Discarded."); return; }

    if (save_transaction(&txn)) puts("Saved successfully.");
    else                        puts("Error: could not write to file.");
}

/* ── add manually ───────────────────────────────────────────────────── */

static void add_manual(void)
{
    Transaction txn;
    memset(&txn, 0, sizeof(txn));
    txn.balance = -1.0;

    read_line("Date (DD-MM-YYYY)                : ", txn.date, sizeof(txn.date));

    char ch[8];
    read_line("Type  D=Debit / C=Credit         : ", ch, sizeof(ch));
    strncpy(txn.type,
            (ch[0] == 'C' || ch[0] == 'c') ? "CREDIT" : "DEBIT",
            MAX_TYPE_LEN - 1);

    txn.amount  = read_double("Amount (Rs)                      : ");
    read_line("Account (e.g. XX1234, or Enter)  : ", txn.account, sizeof(txn.account));
    txn.balance = read_double("Available balance (-1 if unknown): ");
    read_line("Description (payee/info)         : ", txn.description, sizeof(txn.description));

    if (save_transaction(&txn)) puts("Saved successfully.");
    else                        puts("Error: could not write to file.");
}

/* ── main menu ──────────────────────────────────────────────────────── */

int main(void)
{
    static Transaction txns[MAX_TRANSACTIONS];

    puts("================================================");
    puts("      Transaction Message Parser  v1.0          ");
    puts("================================================");

    for (;;) {
        puts("\n  1. Add transaction from SMS");
        puts("  2. Add transaction manually");
        puts("  3. View all transactions");
        puts("  4. Summary (credits / debits / net)");
        puts("  5. Filter by date range");
        puts("  6. Filter by amount range");
        puts("  0. Exit");

        int choice = read_int("\nChoice: ");
        int n;
        char from[24], to[24];
        double mn, mx;

        switch (choice) {
        case 1:
            add_from_sms();
            break;

        case 2:
            add_manual();
            break;

        case 3:
            n = load_transactions(txns, MAX_TRANSACTIONS);
            print_transaction_table(txns, n);
            break;

        case 4:
            n = load_transactions(txns, MAX_TRANSACTIONS);
            print_summary(txns, n);
            break;

        case 5:
            read_line("From date (DD-MM-YYYY): ", from, sizeof(from));
            read_line("To   date (DD-MM-YYYY): ", to,   sizeof(to));
            n = load_transactions(txns, MAX_TRANSACTIONS);
            filter_by_date(txns, n, from, to);
            break;

        case 6:
            mn = read_double("Min amount (Rs): ");
            mx = read_double("Max amount (Rs): ");
            n = load_transactions(txns, MAX_TRANSACTIONS);
            filter_by_amount(txns, n, mn, mx);
            break;

        case 0:
            puts("Goodbye!");
            return 0;

        default:
            puts("Invalid choice, please try again.");
        }
    }
}
