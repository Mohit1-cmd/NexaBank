#ifndef CONFIG_H
#define CONFIG_H

#define SERVER_PORT 8081
#define MAX_CLIENTS 100
#define BUFFER_SIZE 4096
#define MAX_USERNAME 50
#define MAX_PASSWORD 128
#define MAX_NAME 100
#define ACCOUNTS_FILE "data/accounts.dat"
#define USERS_FILE "data/users.dat"
#define TRANSACTIONS_FILE "data/transactions.dat"
#define LOANS_FILE "data/loans.dat"
#define SESSIONS_FILE "data/sessions.dat"
#define FEEDBACK_FILE "data/feedback.dat"
#define WAL_FILE "data/wal.log"
#define AUDIT_FILE "data/audit.log"
#define MIN_TRANSACTION_AMOUNT 0.01
#define MAX_TRANSACTION_AMOUNT 1000000.00
#define MIN_LOAN_AMOUNT 1000.00
#define MAX_LOAN_AMOUNT 10000000.00


#define IS_VALID_AMOUNT(amt) ((amt) > 0 && (amt) >= MIN_TRANSACTION_AMOUNT && (amt) <= MAX_TRANSACTION_AMOUNT)
#define IS_VALID_LOAN_AMOUNT(amt) ((amt) > 0 && (amt) >= MIN_LOAN_AMOUNT && (amt) <= MAX_LOAN_AMOUNT)


#endif
