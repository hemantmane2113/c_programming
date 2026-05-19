#ifndef PARSER_H
#define PARSER_H

#include <stdbool.h>

#define MAX_DATE_LEN  24
#define MAX_TYPE_LEN  8
#define MAX_ACCT_LEN  24
#define MAX_DESC_LEN  128

typedef struct {
    char   date[MAX_DATE_LEN];
    char   type[MAX_TYPE_LEN];   /* "DEBIT" or "CREDIT" */
    double amount;
    char   account[MAX_ACCT_LEN]; /* e.g. "XX1234" */
    double balance;              /* -1.0 if not present in SMS */
    char   description[MAX_DESC_LEN];
} Transaction;

/* Parse an Indian bank SMS alert and fill txn.
   Returns true on success, false if SMS is unrecognised. */
bool parse_sms(const char *sms, Transaction *txn);

#endif /* PARSER_H */
