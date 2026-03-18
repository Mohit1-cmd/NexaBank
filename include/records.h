#ifndef RECORDS_H
#define RECORDS_H

#include "config.h"  
#include <time.h>

typedef enum {
    ROLE_CUSTOMER = 1,
    ROLE_EMPLOYEE = 2,
    ROLE_MANAGER = 3,
    ROLE_ADMIN = 4
} UserRole;

typedef enum {
    ACCOUNT_ACTIVE = 1,
    ACCOUNT_INACTIVE = 0
} AccountStatus;

typedef enum {
    LOAN_PENDING = 0,
    LOAN_ASSIGNED = 1,
    LOAN_APPROVED = 2,
    LOAN_REJECTED = 3
} LoanStatus;

typedef struct {
    int user_id;
    char username[MAX_USERNAME];
    char password[MAX_PASSWORD];
    char name[MAX_NAME];
    UserRole role;
    int is_active;
} User;

typedef struct {
    int account_id;
    int user_id;
    double balance;
    AccountStatus status;
    time_t created_at;
} Account;

typedef struct {
    int transaction_id;
    int account_id;
    char type[20];
    double amount;
    double balance_after;
    int target_account_id; 
    time_t timestamp;
} Transaction;

typedef struct {
    int loan_id;
    int customer_id;
    double amount;
    LoanStatus status;
    int assigned_employee_id;
    time_t applied_at;
    time_t processed_at;
} Loan;

typedef struct {
    int session_id;
    int user_id;
    time_t login_time;
    int is_active;
    char ip_address[16];
} Session;

typedef struct {
    int feedback_id;
    int customer_id;
    char message[500];
    time_t submitted_at;
    int reviewed;
} Feedback;

#endif
