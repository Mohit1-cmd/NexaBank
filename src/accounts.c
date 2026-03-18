#include "accounts.h"
#include "db.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int create_account(int user_id, Account *account) {
    // Check if user already has an account
    char check_query[256];
    snprintf(check_query, sizeof(check_query), 
             "SELECT account_id FROM accounts WHERE user_id=%d", user_id);
             
    if (mysql_query(conn, check_query)) return -1;
    MYSQL_RES *res = mysql_store_result(conn);
    if (res && mysql_num_rows(res) > 0) {
        mysql_free_result(res);
        return -2; // Account exists
    }
    if (res) mysql_free_result(res);

    char insert_query[512];
    snprintf(insert_query, sizeof(insert_query),
             "INSERT INTO accounts (user_id, balance, is_active) "
             "VALUES (%d, 1000.0, 1)", user_id);

    if (mysql_query(conn, insert_query)) {
        db_check_error(conn, "Create account");
        return -1;
    }
    
    account->account_id = mysql_insert_id(conn);
    account->user_id = user_id;
    account->balance = 1000.0;
    account->status = ACCOUNT_ACTIVE;
    account->created_at = time(NULL);
    
    return 0;
}

int get_account_by_user(int user_id, Account *account) {
    char query[256];
    snprintf(query, sizeof(query), 
             "SELECT account_id, balance, is_active "
             "FROM accounts WHERE user_id=%d", user_id);

    if (mysql_query(conn, query)) return -1;

    MYSQL_RES *res = mysql_store_result(conn);
    if (res == NULL) return -1;

    MYSQL_ROW row = mysql_fetch_row(res);
    if (row) {
        account->account_id = atoi(row[0]);
        account->user_id = user_id;
        account->balance = atof(row[1]);
        account->status = atoi(row[2]);
        account->created_at = time(NULL); // DB currently doesn't track this accurately but struct expects it
        mysql_free_result(res);
        return 0;
    }

    mysql_free_result(res);
    return -1;
}

int get_account_by_id(int account_id, Account *account) {
    char query[256];
    snprintf(query, sizeof(query), 
             "SELECT user_id, balance, is_active "
             "FROM accounts WHERE account_id=%d", account_id);

    if (mysql_query(conn, query)) return -1;

    MYSQL_RES *res = mysql_store_result(conn);
    if (res == NULL) return -1;

    MYSQL_ROW row = mysql_fetch_row(res);
    if (row) {
        account->account_id = account_id;
        account->user_id = atoi(row[0]);
        account->balance = atof(row[1]);
        account->status = atoi(row[2]);
        account->created_at = time(NULL);
        mysql_free_result(res);
        return 0;
    }

    mysql_free_result(res);
    return -1;
}

int update_account_balance(int account_id, double new_balance) {
    char query[256];
    snprintf(query, sizeof(query),
             "UPDATE accounts SET balance=%f WHERE account_id=%d",
             new_balance, account_id);

    if (mysql_query(conn, query)) {
        db_check_error(conn, "Update balance");
        return -1;
    }
    
    return mysql_affected_rows(conn) > 0 ? 0 : -1;
}

int activate_account(int account_id) {
    char query[256];
    snprintf(query, sizeof(query),
             "UPDATE accounts SET is_active=1 WHERE account_id=%d",
             account_id);

    if (mysql_query(conn, query)) return -1;
    return 0;
}

int deactivate_account(int account_id) {
    char query[256];
    snprintf(query, sizeof(query),
             "UPDATE accounts SET is_active=0 WHERE account_id=%d",
             account_id);

    if (mysql_query(conn, query)) return -1;
    return 0;
}
