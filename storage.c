#include "storage.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* Fields are pipe-delimited to avoid clashes with comma in descriptions. */

bool save_transaction(const Transaction *txn)
{
    FILE *fp = fopen(STORAGE_FILE, "a");
    if (!fp) return false;
    fprintf(fp, "%s|%s|%.2f|%s|%.2f|%s\n",
            txn->date,
            txn->type,
            txn->amount,
            txn->account[0] ? txn->account : "unknown",
            txn->balance,
            txn->description);
    fclose(fp);
    return true;
}

/* Split `line` in place on `delim`. Returns number of fields found. */
static int split_pipe(char *line, char *fields[], int max_fields)
{
    int n = 0;
    if (n < max_fields) fields[n++] = line;
    for (char *p = line; *p && n < max_fields; p++) {
        if (*p == '|') {
            *p = '\0';
            fields[n++] = p + 1;
        }
    }
    return n;
}

int load_transactions(Transaction *txns, int max_n)
{
    FILE *fp = fopen(STORAGE_FILE, "r");
    if (!fp) return 0;

    int count = 0;
    char line[640];
    while (count < max_n && fgets(line, sizeof(line), fp)) {
        /* strip trailing newline */
        int len = (int)strlen(line);
        if (len > 0 && line[len - 1] == '\n') line[--len] = '\0';
        if (len == 0) continue;

        char *fields[6] = {0};
        int nf = split_pipe(line, fields, 6);
        if (nf < 5) continue;   /* skip malformed rows */

        Transaction *t = &txns[count];
        memset(t, 0, sizeof(*t));
        t->balance = -1.0;

        strncpy(t->date,    fields[0], MAX_DATE_LEN - 1);
        strncpy(t->type,    fields[1], MAX_TYPE_LEN - 1);
        t->amount = atof(fields[2]);
        strncpy(t->account, fields[3], MAX_ACCT_LEN - 1);
        t->balance = atof(fields[4]);
        if (nf >= 6 && fields[5][0])
            strncpy(t->description, fields[5], MAX_DESC_LEN - 1);

        if (t->date[0] && t->type[0])
            count++;
    }
    fclose(fp);
    return count;
}
