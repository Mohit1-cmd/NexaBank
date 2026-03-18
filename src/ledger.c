#include "ledger.h"
#include "accounts.h"
#include "db.h"
#include "protocol.h"      
#include <string.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>


int record_transaction(Transaction *txn) {
    char query[512];
    snprintf(query, sizeof(query),
             "INSERT INTO transactions (sender_id, receiver_id, amount, type, timestamp, status) "
             "VALUES (%d, %d, %f, '%s', %ld, 1)", // 1 for success status as placeholder
             txn->account_id, txn->target_account_id, txn->amount, txn->type, (long)time(NULL));

    if (mysql_query(conn, query)) {
        db_check_error(conn, "Record transaction");
        return -1;
    }
    
    txn->transaction_id = mysql_insert_id(conn);
    txn->timestamp = time(NULL);
    return 0;
}

int get_transaction_history(int account_id, Transaction *txns, int max_count) {
    char query[256];
    snprintf(query, sizeof(query), 
             "SELECT transaction_id, sender_id, receiver_id, amount, type, timestamp "
             "FROM transactions WHERE sender_id=%d OR receiver_id=%d "
             "ORDER BY timestamp DESC LIMIT %d", account_id, account_id, max_count);

    if (mysql_query(conn, query)) return 0;

    MYSQL_RES *res = mysql_store_result(conn);
    if (res == NULL) return 0;

    int count = 0;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        txns[count].transaction_id = atoi(row[0]);
        // By schema sender_id/receiver_id are tracked. Map them locally:
        txns[count].account_id = atoi(row[1]);
        txns[count].target_account_id = atoi(row[2]);
        txns[count].amount = atof(row[3]);
        strncpy(txns[count].type, row[4], sizeof(txns[count].type) - 1);
        txns[count].timestamp = atol(row[5]);
        // Note: balance_after won't be perfectly historical reconstructed without deeper schema tracking, 
        // but GUI doesn't heavily depend on it natively.
        txns[count].balance_after = 0.0; 
        
        count++;
    }

    mysql_free_result(res);
    return count;
}


int deposit(int account_id, double amount) {
    if (amount <= 0) return -1;
    
    Account acc;
    if (get_account_by_id(account_id, &acc) < 0) return -1;
    if (acc.status != ACCOUNT_ACTIVE) return -2;
    
    double new_balance = acc.balance + amount;
    if (update_account_balance(account_id, new_balance) < 0) return -1;
    
    Transaction txn = {0};
    txn.account_id = account_id;
    txn.target_account_id = 0;
    strncpy(txn.type, "DEPOSIT", sizeof(txn.type));
    txn.amount = amount;
    txn.balance_after = new_balance;
    record_transaction(&txn);
    
    return 0;
}

int withdraw(int account_id, double amount) {
    if (amount <= 0) return -1;
    
    Account acc;
    if (get_account_by_id(account_id, &acc) < 0) return -1;
    if (acc.status != ACCOUNT_ACTIVE) return -2;
    if (acc.balance < amount) return -3; // Insufficient funds
    
    double new_balance = acc.balance - amount;
    if (update_account_balance(account_id, new_balance) < 0) return -1;
    
    Transaction txn = {0};
    txn.account_id = account_id;
    txn.target_account_id = 0;
    strncpy(txn.type, "WITHDRAW", sizeof(txn.type));
    txn.amount = amount;
    txn.balance_after = new_balance;
    record_transaction(&txn);
    
    return 0;
}

int transfer(int from_account, int to_account, double amount) {
    if (amount <= 0) return -1;
    if (from_account == to_account) return -1;
    
    Account from_acc, to_acc;
    if (get_account_by_id(from_account, &from_acc) < 0) return -1;
    if (get_account_by_id(to_account, &to_acc) < 0) return -1;
    if (from_acc.status != ACCOUNT_ACTIVE || to_acc.status != ACCOUNT_ACTIVE) return -2;
    if (from_acc.balance < amount) return -3;
    
    // We can use native MYSQL transactions to ensure atomicity
    mysql_autocommit(conn, 0); // Disable auto-commit
    
    // Deduct from sender
    double new_from_balance = from_acc.balance - amount;
    if (update_account_balance(from_account, new_from_balance) < 0) {
        mysql_rollback(conn);
        mysql_autocommit(conn, 1);
        return -1;
    }
    
    // Add to receiver
    double new_to_balance = to_acc.balance + amount;
    if (update_account_balance(to_account, new_to_balance) < 0) {
        mysql_rollback(conn);
        mysql_autocommit(conn, 1);
        return -1;
    }
    
    // Record transaction logic
    Transaction txn_from = {0};
    txn_from.account_id = from_account;
    txn_from.target_account_id = to_account;
    strncpy(txn_from.type, "TRANSFER_OUT", sizeof(txn_from.type));
    txn_from.amount = amount;
    txn_from.balance_after = new_from_balance;
    record_transaction(&txn_from);
    
    Transaction txn_to = {0};
    txn_to.account_id = to_account;
    txn_to.target_account_id = from_account;
    strncpy(txn_to.type, "TRANSFER_IN", sizeof(txn_to.type));
    txn_to.amount = amount;
    txn_to.balance_after = new_to_balance;
    record_transaction(&txn_to);
    
    // Finalize
    mysql_commit(conn);
    mysql_autocommit(conn, 1); // Re-enable
    
    return 0;
}
