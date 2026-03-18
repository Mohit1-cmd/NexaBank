#ifndef LEDGER_H
#define LEDGER_H

#include "records.h"

int record_transaction(Transaction *txn);
int get_transaction_history(int account_id, Transaction *txns, int max_count);
int deposit(int account_id, double amount);
int withdraw(int account_id, double amount);
int transfer(int from_account, int to_account, double amount);

#endif
