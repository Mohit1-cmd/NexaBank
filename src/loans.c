#include "loans.h"
#include "db.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

int apply_for_loan(int customer_id, double amount, Loan *loan) {
    char insert_query[512];
    snprintf(insert_query, sizeof(insert_query),
             "INSERT INTO loans (user_id, amount, status, assigned_employee_id) "
             "VALUES (%d, %f, %d, -1)", customer_id, amount, LOAN_PENDING);

    if (mysql_query(conn, insert_query)) {
        db_check_error(conn, "Apply for loan");
        return -1;
    }
    
    loan->loan_id = mysql_insert_id(conn);
    loan->customer_id = customer_id;
    loan->amount = amount;
    loan->status = LOAN_PENDING;
    loan->assigned_employee_id = -1;
    loan->applied_at = time(NULL);
    loan->processed_at = 0;
    
    return 0;
}

int get_loans_by_customer(int customer_id, Loan *loans, int max_count) {
    char query[256];
    snprintf(query, sizeof(query), 
             "SELECT loan_id, amount, status, assigned_employee_id "
             "FROM loans WHERE user_id=%d LIMIT %d", customer_id, max_count);

    if (mysql_query(conn, query)) return 0;

    MYSQL_RES *res = mysql_store_result(conn);
    if (res == NULL) return 0;

    int count = 0;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        loans[count].loan_id = atoi(row[0]);
        loans[count].customer_id = customer_id;
        loans[count].amount = atof(row[1]);
        loans[count].status = atoi(row[2]);
        loans[count].assigned_employee_id = atoi(row[3]);
        loans[count].applied_at = time(NULL); // Mocked for struct
        loans[count].processed_at = 0;
        
        count++;
    }

    mysql_free_result(res);
    return count;
}

int get_assigned_loans(int employee_id, Loan *loans, int max_count) {
    char query[256];
    snprintf(query, sizeof(query), 
             "SELECT loan_id, user_id, amount, status "
             "FROM loans WHERE assigned_employee_id=%d LIMIT %d", employee_id, max_count);

    if (mysql_query(conn, query)) return 0;

    MYSQL_RES *res = mysql_store_result(conn);
    if (res == NULL) return 0;

    int count = 0;
    MYSQL_ROW row;
    while ((row = mysql_fetch_row(res))) {
        loans[count].loan_id = atoi(row[0]);
        loans[count].customer_id = atoi(row[1]);
        loans[count].amount = atof(row[2]);
        loans[count].status = atoi(row[3]);
        loans[count].assigned_employee_id = employee_id;
        loans[count].applied_at = time(NULL); // Mocked for struct
        loans[count].processed_at = 0;
        
        count++;
    }

    mysql_free_result(res);
    return count;
}

int assign_loan_to_employee(int loan_id, int employee_id) {
    char query[256];
    snprintf(query, sizeof(query),
             "UPDATE loans SET assigned_employee_id=%d, status=%d WHERE loan_id=%d",
             employee_id, LOAN_ASSIGNED, loan_id);

    if (mysql_query(conn, query)) {
        db_check_error(conn, "Assign loan");
        return -1;
    }
    
    return mysql_affected_rows(conn) > 0 ? 0 : -1;
}

int process_loan(int loan_id, LoanStatus status) {
    char query[256];
    snprintf(query, sizeof(query),
             "UPDATE loans SET status=%d WHERE loan_id=%d",
             status, loan_id);

    if (mysql_query(conn, query)) {
        db_check_error(conn, "Process loan");
        return -1;
    }
    
    return mysql_affected_rows(conn) > 0 ? 0 : -1;
}
