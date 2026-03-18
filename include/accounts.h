#ifndef ACCOUNTS_H
#define ACCOUNTS_H

#include "records.h"

int create_account(int user_id, Account *account);
int get_account_by_user(int user_id, Account *account);
int get_account_by_id(int account_id, Account *account);
int update_account_balance(int account_id, double new_balance);
int activate_account(int account_id);
int deactivate_account(int account_id);

#endif
