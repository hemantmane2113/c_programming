#ifndef DISPLAY_H
#define DISPLAY_H

#include "parser.h"

void print_transaction_table(const Transaction *txns, int n);
void print_summary(const Transaction *txns, int n);
void filter_by_date(const Transaction *txns, int n,
                    const char *from, const char *to);
void filter_by_amount(const Transaction *txns, int n,
                      double min_amt, double max_amt);

#endif /* DISPLAY_H */
