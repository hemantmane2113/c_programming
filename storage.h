#ifndef STORAGE_H
#define STORAGE_H

#include "parser.h"

#define STORAGE_FILE     "transactions.csv"
#define MAX_TRANSACTIONS 2000

bool save_transaction(const Transaction *txn);
int  load_transactions(Transaction *txns, int max_n);

#endif /* STORAGE_H */
