#ifndef LOANS_H
#define LOANS_H

#include "records.h"

int apply_for_loan(int customer_id, double amount, Loan *loan);
int get_loans_by_customer(int customer_id, Loan *loans, int max_count);
int get_assigned_loans(int employee_id, Loan *loans, int max_count);
int assign_loan_to_employee(int loan_id, int employee_id);
int process_loan(int loan_id, LoanStatus status);

#endif
