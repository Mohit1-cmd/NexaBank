#include "router.h"
#include "db.h"
#include "auth.h"
#include "sessions.h"
#include "accounts.h"
#include "ledger.h"
#include "loans.h"
#include "audit.h"
#include "config.h"
#include <string.h>
#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>         


void route_message(Message *msg, Response *resp, int client_fd) {
    (void)client_fd;
    memset(resp, 0, sizeof(Response));
    
    switch(msg->type) {
        case MSG_LOGIN: {
            User user;
            if (authenticate_user(msg->username, msg->password, &user) == 0) {
                Session session;
                if (create_session(user.user_id, "127.0.0.1", &session) == 0) {
                    resp->status = RESP_SUCCESS;
                    snprintf(resp->message, sizeof(resp->message), 
                            "Login successful. Session: %d", session.session_id);
                    snprintf(resp->data, sizeof(resp->data), "%d:%d:%d", 
                            user.user_id, session.session_id, user.role);
                    audit_log(user.user_id, "LOGIN", "Successful login");
                } else {
                    resp->status = RESP_CONFLICT;
                    strcpy(resp->message, "User already logged in");
                }
            } else {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid credentials");
            }
            break;
        }
        
        case MSG_LOGOUT: {
            if (validate_session(msg->session_id, msg->user_id)) {
                destroy_session(msg->session_id);
                resp->status = RESP_SUCCESS;
                strcpy(resp->message, "You have been signed out of NexaBank.");
                audit_log(msg->user_id, "LOGOUT", "User logged out");
            } else {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
            }
            break;
        }
        
        case MSG_VIEW_BALANCE: {
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            
            Account acc;
            if (get_account_by_user(msg->user_id, &acc) == 0) {
                resp->status = RESP_SUCCESS;
                resp->balance = acc.balance;
                snprintf(resp->message, sizeof(resp->message), 
                        "Account Balance: %.2f", acc.balance);
            } else {
                resp->status = RESP_NOT_FOUND;
                strcpy(resp->message, "Account not found");
            }
            break;
        }
        
        case MSG_DEPOSIT: {
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            
            if (msg->amount <= 0) {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Invalid amount. Deposit amount must be positive.");
                break;
            }
            
            if (msg->amount < MIN_TRANSACTION_AMOUNT) {
                resp->status = RESP_FAILURE;
                snprintf(resp->message, sizeof(resp->message), 
                        "Minimum deposit amount is Rs. %.2f", MIN_TRANSACTION_AMOUNT);
                break;
            }
            
            if (msg->amount > MAX_TRANSACTION_AMOUNT) {
                resp->status = RESP_FAILURE;
                snprintf(resp->message, sizeof(resp->message), 
                        "Maximum deposit amount is Rs. %.2f", MAX_TRANSACTION_AMOUNT);
                break;
            }
            
            Account acc;
            if (get_account_by_user(msg->user_id, &acc) == 0) {
                if (deposit(acc.account_id, msg->amount) == 0) {
                    resp->status = RESP_SUCCESS;
                    snprintf(resp->message, sizeof(resp->message), 
                            "Deposited Rs. %.2f successfully", msg->amount);
                    audit_log(msg->user_id, "DEPOSIT", resp->message);
                } else {
                    resp->status = RESP_FAILURE;
                    strcpy(resp->message, "Deposit failed");
                }
            } else {
                resp->status = RESP_NOT_FOUND;
                strcpy(resp->message, "Account not found");
            }
            break;
        }

        
        case MSG_WITHDRAW: {
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            
            if (msg->amount <= 0) {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Invalid amount. Withdrawal amount must be positive.");
                break;
            }
            
            if (msg->amount < MIN_TRANSACTION_AMOUNT) {
                resp->status = RESP_FAILURE;
                snprintf(resp->message, sizeof(resp->message), 
                        "Minimum withdrawal amount is Rs. %.2f", MIN_TRANSACTION_AMOUNT);
                break;
            }
            
            if (msg->amount > MAX_TRANSACTION_AMOUNT) {
                resp->status = RESP_FAILURE;
                snprintf(resp->message, sizeof(resp->message), 
                        "Maximum withdrawal amount is Rs. %.2f", MAX_TRANSACTION_AMOUNT);
                break;
            }
            
            Account acc;
            if (get_account_by_user(msg->user_id, &acc) == 0) {
                int result = withdraw(acc.account_id, msg->amount);
                if (result == 0) {
                    resp->status = RESP_SUCCESS;
                    snprintf(resp->message, sizeof(resp->message), 
                            "Withdrew Rs. %.2f successfully", msg->amount);
                    audit_log(msg->user_id, "WITHDRAW", resp->message);
                } else if (result == -3) {
                    resp->status = RESP_FAILURE;
                    strcpy(resp->message, "Insufficient funds");
                } else {
                    resp->status = RESP_FAILURE;
                    strcpy(resp->message, "Withdrawal failed");
                }
            } else {
                resp->status = RESP_NOT_FOUND;
                strcpy(resp->message, "Account not found");
            }
            break;
        }

        
        case MSG_CHANGE_PASSWORD: {
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            
            char old_pass[MAX_PASSWORD], new_pass[MAX_PASSWORD];
            sscanf(msg->data, "%[^:]:%s", old_pass, new_pass);
            
            if (change_password(msg->user_id, old_pass, new_pass) == 0) {
                resp->status = RESP_SUCCESS;
                strcpy(resp->message, "Password changed successfully");
                audit_log(msg->user_id, "CHANGE_PASSWORD", "Password updated");
            } else {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Password change failed. Check old password.");
            }
            break;
        }
        
        case MSG_ADD_FEEDBACK: {
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            
            char insert_query[512];
            snprintf(insert_query, sizeof(insert_query),
                     "INSERT INTO feedback (user_id, message, submitted_at, reviewed) "
                     "VALUES (%d, '%s', %ld, 0)", 
                     msg->user_id, msg->data, (long)time(NULL));
                     
            if (mysql_query(conn, insert_query)) {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Failed to submit feedback");
            } else {
                resp->status = RESP_SUCCESS;
                snprintf(resp->message, sizeof(resp->message), 
                        "Feedback submitted successfully. ID: %llu", mysql_insert_id(conn));
                audit_log(msg->user_id, "ADD_FEEDBACK", "Feedback added");
            }
            break;
        }

        
        case MSG_VIEW_TRANSACTIONS: {
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            
            Account acc;
            if (get_account_by_user(msg->user_id, &acc) == 0) {
                Transaction txns[50];
                int count = get_transaction_history(acc.account_id, txns, 50);
                
                resp->status = RESP_SUCCESS;
                resp->count = count;
                snprintf(resp->message, sizeof(resp->message), 
                        "Retrieved %d transactions", count);
                
                
                char *ptr = resp->data;
                int actual_count = 0;
                
                for (int i = 0; i < count && i < 50; i++) {
                    int written = snprintf(ptr, resp->data + sizeof(resp->data) - ptr,
                                    "%d|%s|%.2f|%.2f|%d\n",
                                    txns[i].transaction_id, 
                                    txns[i].type,
                                    txns[i].amount, 
                                    txns[i].balance_after,
                                    txns[i].target_account_id);
                    
                    if (written > 0 && written < (resp->data + sizeof(resp->data) - ptr)) {
                        ptr += written;
                        actual_count++;
                    }
                }
                
                resp->count = actual_count;
            } else {
                resp->status = RESP_NOT_FOUND;
                strcpy(resp->message, "Account not found");
            }
            break;
        }

        
        case MSG_ADD_CUSTOMER: {
            // Employee/Admin only - check role
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            
            User new_user = {0};
            sscanf(msg->data, "%[^:]:%[^:]:%s", 
                   new_user.username, new_user.password, new_user.name);
            new_user.role = ROLE_CUSTOMER;
            
            if (create_user(&new_user) == 0) {
                Account acc;
                create_account(new_user.user_id, &acc);
                
                resp->status = RESP_SUCCESS;
                snprintf(resp->message, sizeof(resp->message), 
                        "Customer created. ID: %d, Account: %d", 
                        new_user.user_id, acc.account_id);
                audit_log(msg->user_id, "ADD_CUSTOMER", resp->message);
            } else {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Failed to create customer");
            }
            break;
        }
        
        case MSG_ASSIGN_LOAN: {
            // Manager only
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            
            int loan_id, emp_id;
            sscanf(msg->data, "%d:%d", &loan_id, &emp_id);
            
            if (assign_loan_to_employee(loan_id, emp_id) == 0) {
                resp->status = RESP_SUCCESS;
                snprintf(resp->message, sizeof(resp->message), 
                        "Loan %d assigned to employee %d", loan_id, emp_id);
                audit_log(msg->user_id, "ASSIGN_LOAN", resp->message);
            } else {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Failed to assign loan");
            }
            break;
        }
        
        case MSG_PROCESS_LOAN: {
            // Employee only
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            int loan_id, status;
            sscanf(msg->data, "%d:%d", &loan_id, &status);
            // Process the loan via SQL
            if (process_loan(loan_id, (LoanStatus)status) == 0) {
                if (status == LOAN_APPROVED) {
                    // Get loan details from DB to credit account
                    char lq[128];
                    snprintf(lq, sizeof(lq),
                        "SELECT user_id, amount FROM loans WHERE loan_id=%d", loan_id);
                    int credited = 0;
                    if (mysql_query(conn, lq) == 0) {
                        MYSQL_RES *lres = mysql_store_result(conn);
                        MYSQL_ROW lrow = mysql_fetch_row(lres);
                        if (lrow) {
                            int cust_id = atoi(lrow[0]);
                            double amount = atof(lrow[1]);
                            Account customer_acc;
                            if (get_account_by_user(cust_id, &customer_acc) == 0) {
                                if (deposit(customer_acc.account_id, amount) == 0) {
                                    resp->status = RESP_SUCCESS;
                                    snprintf(resp->message, sizeof(resp->message),
                                        "Loan %d approved. Rs. %.2f credited to account %d",
                                        loan_id, amount, customer_acc.account_id);
                                    char log_msg[256];
                                    snprintf(log_msg, sizeof(log_msg),
                                        "Approved loan %d, credited Rs. %.2f to account %d",
                                        loan_id, amount, customer_acc.account_id);
                                    audit_log(msg->user_id, "PROCESS_LOAN_APPROVED", log_msg);
                                    credited = 1;
                                }
                            }
                        }
                        mysql_free_result(lres);
                    }
                    if (!credited) {
                        resp->status = RESP_FAILURE;
                        strcpy(resp->message, "Loan approved but failed to credit amount.");
                    }
                } else if (status == LOAN_REJECTED) {
                    resp->status = RESP_SUCCESS;
                    snprintf(resp->message, sizeof(resp->message), "Loan %d rejected", loan_id);
                    audit_log(msg->user_id, "PROCESS_LOAN_REJECTED", resp->message);
                } else {
                    resp->status = RESP_SUCCESS;
                    snprintf(resp->message, sizeof(resp->message), "Loan %d processed", loan_id);
                    audit_log(msg->user_id, "PROCESS_LOAN", resp->message);
                }
            } else {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Failed to process loan");
            }
            break;
        }

        
        case MSG_ACTIVATE_ACCOUNT:
        case MSG_DEACTIVATE_ACCOUNT: {
            // Manager only
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            
            int result = (msg->type == MSG_ACTIVATE_ACCOUNT) ? 
                         activate_account(msg->target_id) : 
                         deactivate_account(msg->target_id);
            
            if (result == 0) {
                resp->status = RESP_SUCCESS;
                snprintf(resp->message, sizeof(resp->message), 
                        "Account %d %s", msg->target_id,
                        (msg->type == MSG_ACTIVATE_ACCOUNT) ? "activated" : "deactivated");
                audit_log(msg->user_id, 
                         (msg->type == MSG_ACTIVATE_ACCOUNT) ? "ACTIVATE" : "DEACTIVATE",
                         resp->message);
            } else {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Operation failed");
            }
            break;
        }
        

        case MSG_ADD_EMPLOYEE: {
            // Admin only - check role
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            
            // Parse employee data from message
            User new_employee = {0};
            char role_str[20];
            sscanf(msg->data, "%[^:]:%[^:]:%[^:]:%s", 
                new_employee.username, 
                new_employee.password, 
                new_employee.name,
                role_str);
            
            // Set role based on input (default to EMPLOYEE)
            if (strcmp(role_str, "MANAGER") == 0) {
                new_employee.role = ROLE_MANAGER;
            } else if (strcmp(role_str, "EMPLOYEE") == 0) {
                new_employee.role = ROLE_EMPLOYEE;
            } else {
                new_employee.role = ROLE_EMPLOYEE; // Default
            }
            
            // Create the employee user
            int result = create_user(&new_employee);
            
            if (result == 0) {
                resp->status = RESP_SUCCESS;
                snprintf(resp->message, sizeof(resp->message), 
                        "Employee created successfully. ID: %d, Role: %s", 
                        new_employee.user_id,
                        (new_employee.role == ROLE_MANAGER) ? "Manager" : "Employee");
                
                // Log the action
                char log_msg[256];
                snprintf(log_msg, sizeof(log_msg), 
                        "Created employee ID %d (%s) with role %d", 
                        new_employee.user_id, new_employee.username, new_employee.role);
                audit_log(msg->user_id, "ADD_EMPLOYEE", log_msg);
            } else if (result == -2) {
                resp->status = RESP_CONFLICT;
                strcpy(resp->message, "Username already exists. Choose a different username.");
            } else {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Failed to create employee. Please try again.");
            }
            break;
        }

        case MSG_LIST_CUSTOMERS: {
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            if (mysql_query(conn, "SELECT user_id, username, name, is_active FROM users WHERE role=1")) {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "DB error listing customers");
                break;
            }
            MYSQL_RES *res = mysql_store_result(conn);
            MYSQL_ROW row;
            int count = 0;
            char *ptr = resp->data;
            int remaining = sizeof(resp->data);
            while ((row = mysql_fetch_row(res))) {
                int written = snprintf(ptr, remaining, "%s|%s|%s|%s\n",
                    row[0], row[1], row[2], atoi(row[3]) ? "Active" : "Inactive");
                if (written > 0 && written < remaining) { ptr += written; remaining -= written; count++; }
            }
            mysql_free_result(res);
            resp->status = RESP_SUCCESS;
            resp->count = count;
            snprintf(resp->message, sizeof(resp->message), "Found %d customer(s)", count);
            break;
        }


        case MSG_MODIFY_CUSTOMER: {
            // Admin/Employee only
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            
            int customer_id, field_choice;
            char new_value[256];
            
            // Parse
            sscanf(msg->data, "%d:%d:%[^\n]", &customer_id, &field_choice, new_value);
            
            // Get customer user record 
            User customer;
            if (get_user_by_id(customer_id, &customer) < 0) {
                resp->status = RESP_NOT_FOUND;
                strcpy(resp->message, "Customer not found");
                break;
            }
            
            // Verify it's actually a customer
            if (customer.role != ROLE_CUSTOMER) {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "User is not a customer");
                break;
            }
            
            // Modify based on field choice
            switch (field_choice) {
                case 1: // Modify Name
                    strncpy(customer.name, new_value, MAX_NAME - 1);
                    customer.name[MAX_NAME - 1] = '\0';
                    break;
                    
                case 2: // Modify Username
                    strncpy(customer.username, new_value, MAX_USERNAME - 1);
                    customer.username[MAX_USERNAME - 1] = '\0';
                    break;
                    
                case 3: // Modify Password
                    strncpy(customer.password, new_value, MAX_PASSWORD - 1);
                    customer.password[MAX_PASSWORD - 1] = '\0';
                    break;
                    
                case 4: // Activate Account
                    customer.is_active = 1;
                    break;
                    
                case 5: // Deactivate Account
                    customer.is_active = 0;
                    break;
                    
                default:
                    resp->status = RESP_FAILURE;
                    strcpy(resp->message, "Invalid field choice");
                    break;
            }
            
            // Update the user record
            if (update_user(&customer) == 0) {
                resp->status = RESP_SUCCESS;
                snprintf(resp->message, sizeof(resp->message), 
                        "Customer details updated successfully");
                
                // Log the action
                char log_msg[256];
                const char *fields[] = {"", "Name", "Username", "Password", "Activated", "Deactivated"};
                snprintf(log_msg, sizeof(log_msg), 
                        "Modified customer ID %d: %s changed", 
                        customer_id, fields[field_choice]);
                audit_log(msg->user_id, "MODIFY_CUSTOMER", log_msg);
            } else {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Failed to update customer details");
            }
            break;
        }


        case MSG_LIST_EMPLOYEES: {
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            if (mysql_query(conn, "SELECT user_id, username, name, role, is_active FROM users WHERE role IN (2,3)")) {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "DB error listing employees");
                break;
            }
            MYSQL_RES *res = mysql_store_result(conn);
            MYSQL_ROW row;
            int count = 0;
            char *ptr = resp->data;
            int remaining = sizeof(resp->data);
            while ((row = mysql_fetch_row(res))) {
                const char *role_str = (atoi(row[3]) == ROLE_MANAGER) ? "Manager" : "Employee";
                int written = snprintf(ptr, remaining, "%s|%s|%s|%s|%s\n",
                    row[0], row[1], row[2], role_str, atoi(row[4]) ? "Active" : "Inactive");
                if (written > 0 && written < remaining) { ptr += written; remaining -= written; count++; }
            }
            mysql_free_result(res);
            resp->status = RESP_SUCCESS;
            resp->count = count;
            snprintf(resp->message, sizeof(resp->message), "Found %d employee(s)", count);
            break;
        }

        case MSG_MODIFY_EMPLOYEE: {
            // Admin only
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            
            int employee_id, field_choice;
            char new_value[256];
            
            // Parse: employee_id:field_choice:new_value
            sscanf(msg->data, "%d:%d:%[^\n]", &employee_id, &field_choice, new_value);
            
            // Get employee user record
            User employee;
            if (get_user_by_id(employee_id, &employee) < 0) {
                resp->status = RESP_NOT_FOUND;
                strcpy(resp->message, "Employee not found");
                break;
            }
            
            // Verify it's actually an employee or manager
            if (employee.role != ROLE_EMPLOYEE && employee.role != ROLE_MANAGER) {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "User is not an employee or manager");
                break;
            }
            
            // Prevent admin from modifying themselves
            if (employee_id == msg->user_id) {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Cannot modify your own account. Use 'Change Password' instead.");
                break;
            }
            
            // Modify based on field choice
            switch (field_choice) {
                case 1: // Modify Name
                    strncpy(employee.name, new_value, MAX_NAME - 1);
                    employee.name[MAX_NAME - 1] = '\0';
                    break;
                    
                case 2: // Modify Username
                    strncpy(employee.username, new_value, MAX_USERNAME - 1);
                    employee.username[MAX_USERNAME - 1] = '\0';
                    break;
                    
                case 3: // Modify Password
                    strncpy(employee.password, new_value, MAX_PASSWORD - 1);
                    employee.password[MAX_PASSWORD - 1] = '\0';
                    break;
                    
                case 4: // Change Role to Employee
                    employee.role = ROLE_EMPLOYEE;
                    break;
                    
                case 5: // Change Role to Manager
                    employee.role = ROLE_MANAGER;
                    break;
                    
                case 6: // Activate Account
                    employee.is_active = 1;
                    break;
                    
                case 7: // Deactivate Account
                    employee.is_active = 0;
                    break;
                    
                default:
                    resp->status = RESP_FAILURE;
                    strcpy(resp->message, "Invalid field choice");
                    break;
            }
            
            // Update the user record
            if (update_user(&employee) == 0) {
                resp->status = RESP_SUCCESS;
                snprintf(resp->message, sizeof(resp->message), 
                        "Employee details updated successfully");
                
                // Log the action
                char log_msg[256];
                const char *fields[] = {"", "Name", "Username", "Password", 
                                    "Role to Employee", "Role to Manager", 
                                    "Activated", "Deactivated"};
                snprintf(log_msg, sizeof(log_msg), 
                        "Modified employee ID %d: %s changed", 
                        employee_id, fields[field_choice]);
                audit_log(msg->user_id, "MODIFY_EMPLOYEE", log_msg);
            } else {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Failed to update employee details");
            }
            break;
        }


        case MSG_LIST_ALL_USERS: {
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            if (mysql_query(conn, "SELECT user_id, username, name, role, is_active FROM users")) {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "DB error listing users");
                break;
            }
            MYSQL_RES *res = mysql_store_result(conn);
            MYSQL_ROW row;
            int count = 0;
            char *ptr = resp->data;
            int remaining = sizeof(resp->data);
            const char *role_names[] = {"Unknown", "Customer", "Employee", "Manager", "Admin"};
            while ((row = mysql_fetch_row(res))) {
                int role = atoi(row[3]);
                const char *role_str = (role >= 1 && role <= 4) ? role_names[role] : "Unknown";
                int written = snprintf(ptr, remaining, "%s|%s|%s|%s|%s\n",
                    row[0], row[1], row[2], role_str, atoi(row[4]) ? "Active" : "Inactive");
                if (written > 0 && written < remaining) { ptr += written; remaining -= written; count++; }
            }
            mysql_free_result(res);
            resp->status = RESP_SUCCESS;
            resp->count = count;
            snprintf(resp->message, sizeof(resp->message), "Found %d user(s)", count);
            break;
        }


        case MSG_MANAGE_ROLES: {
                // Admin only
                if (!validate_session(msg->session_id, msg->user_id)) {
                    resp->status = RESP_UNAUTHORIZED;
                    strcpy(resp->message, "Invalid session");
                    break;
                }
                
                int target_user_id, new_role;
                
                // Parse: target_user_id:new_role
                sscanf(msg->data, "%d:%d", &target_user_id, &new_role);
                
                // Validate new role
                if (new_role < ROLE_CUSTOMER || new_role > ROLE_ADMIN) {
                    resp->status = RESP_FAILURE;
                    strcpy(resp->message, "Invalid role specified");
                    break;
                }
                
                // Prevent admin from changing their own role
                if (target_user_id == msg->user_id) {
                    resp->status = RESP_FAILURE;
                    strcpy(resp->message, "Cannot change your own role");
                    break;
                }
                
                // Get target user record
                User target_user;
                if (get_user_by_id(target_user_id, &target_user) < 0) {
                    resp->status = RESP_NOT_FOUND;
                    strcpy(resp->message, "User not found");
                    break;
                }
                
                // Store old role for logging
                UserRole old_role = target_user.role;
                
                // Update role
                target_user.role = (UserRole)new_role;
                
                // Update the user record
                if (update_user(&target_user) == 0) {
                    resp->status = RESP_SUCCESS;
                    
                    const char *role_names[] = {"Unknown", "Customer", "Employee", "Manager", "Admin"};
                    snprintf(resp->message, sizeof(resp->message), 
                            "Role changed successfully from %s to %s",
                            role_names[old_role],
                            role_names[new_role]);
                    
                    // Log the action
                    char log_msg[256];
                    snprintf(log_msg, sizeof(log_msg), 
                            "Changed role for user ID %d (%s) from %s to %s", 
                            target_user_id, 
                            target_user.username,
                            role_names[old_role],
                            role_names[new_role]);
                    audit_log(msg->user_id, "MANAGE_ROLES", log_msg);
                    
                    // Pack response data with user info
                    snprintf(resp->data, sizeof(resp->data), 
                            "%d|%s|%s|%s", 
                            target_user_id,
                            target_user.username,
                            role_names[old_role],
                            role_names[new_role]);
                } else {
                    resp->status = RESP_FAILURE;
                    strcpy(resp->message, "Failed to update user role");
                }
                break;
            }

        case MSG_VIEW_CUSTOMER_ACCOUNTS: {
            // Manager/Admin only
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            if (mysql_query(conn,
                "SELECT u.user_id, u.username, u.name, a.account_id, a.is_active, a.balance "
                "FROM users u LEFT JOIN accounts a ON u.user_id=a.user_id WHERE u.role=1")) {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "DB error");
                break;
            }
            MYSQL_RES *res = mysql_store_result(conn);
            MYSQL_ROW row;
            int count = 0;
            char *ptr = resp->data;
            int remaining = sizeof(resp->data);
            while ((row = mysql_fetch_row(res))) {
                const char *acc_id = row[3] ? row[3] : "0";
                const char *acc_status = row[4] ? (atoi(row[4]) ? "Active" : "Inactive") : "No Account";
                const char *bal = row[5] ? row[5] : "0.00";
                int written = snprintf(ptr, remaining, "%s|%s|%s|%s|%s|%s\n",
                    row[0], row[1], row[2], acc_id, acc_status, bal);
                if (written > 0 && written < remaining) { ptr += written; remaining -= written; count++; }
            }
            mysql_free_result(res);
            resp->status = RESP_SUCCESS;
            resp->count = count;
            snprintf(resp->message, sizeof(resp->message), "Found %d customer account(s)", count);
            break;
        }

        case MSG_VIEW_PENDING_LOANS: {
            // Manager only
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            if (mysql_query(conn,
                "SELECT l.loan_id, l.user_id, u.name, l.amount, l.status, "
                "IFNULL(e.name,'Unassigned') "
                "FROM loans l JOIN users u ON l.user_id=u.user_id "
                "LEFT JOIN users e ON l.assigned_employee_id=e.user_id "
                "WHERE l.status IN (0,1)")) {
                resp->status = RESP_FAILURE; strcpy(resp->message, "DB error"); break;
            }
            MYSQL_RES *res = mysql_store_result(conn);
            MYSQL_ROW row;
            int count = 0;
            char *ptr = resp->data;
            int remaining = sizeof(resp->data);
            const char *loan_statuses[] = {"Pending","Assigned","Approved","Rejected"};
            while ((row = mysql_fetch_row(res))) {
                int st = atoi(row[4]);
                const char *st_str = (st>=0&&st<=3) ? loan_statuses[st] : "Unknown";
                int written = snprintf(ptr, remaining, "%s|%s|%s|%s|%s|%s\n",
                    row[0], row[1], row[2], row[3], st_str, row[5]);
                if (written > 0 && written < remaining) { ptr += written; remaining -= written; count++; }
            }
            mysql_free_result(res);
            resp->status = RESP_SUCCESS;
            resp->count = count;
            snprintf(resp->message, sizeof(resp->message), "Found %d pending/assigned loan(s)", count);
            break;
        }


        case MSG_VIEW_ALL_LOANS: {
            // Manager/Employee
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            if (mysql_query(conn,
                "SELECT l.loan_id, l.user_id, u.name, l.amount, l.status "
                "FROM loans l JOIN users u ON l.user_id=u.user_id")) {
                resp->status = RESP_FAILURE; strcpy(resp->message, "DB error"); break;
            }
            MYSQL_RES *res = mysql_store_result(conn);
            MYSQL_ROW row;
            int count = 0;
            char *ptr = resp->data;
            int remaining = sizeof(resp->data);
            const char *loan_statuses[] = {"Pending","Assigned","Approved","Rejected"};
            while ((row = mysql_fetch_row(res))) {
                int st = atoi(row[4]);
                const char *st_str = (st>=0&&st<=3) ? loan_statuses[st] : "Unknown";
                int written = snprintf(ptr, remaining, "%s|%s|%s|%s|%s\n",
                    row[0], row[1], row[2], row[3], st_str);
                if (written > 0 && written < remaining) { ptr += written; remaining -= written; count++; }
            }
            mysql_free_result(res);
            resp->status = RESP_SUCCESS;
            resp->count = count;
            snprintf(resp->message, sizeof(resp->message), "Found %d loan(s)", count);
            break;
        }

        case MSG_VIEW_ALL_FEEDBACK: {
            // Manager/Admin only
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            if (mysql_query(conn,
                "SELECT f.id, f.user_id, u.name, f.message, f.timestamp, f.reviewed "
                "FROM feedback f JOIN users u ON f.user_id=u.user_id ORDER BY f.id DESC")) {
                resp->status = RESP_FAILURE; strcpy(resp->message, "DB error"); break;
            }
            MYSQL_RES *res = mysql_store_result(conn);
            MYSQL_ROW row;
            int count = 0;
            char *ptr = resp->data;
            int remaining = sizeof(resp->data);
            while ((row = mysql_fetch_row(res))) {
                const char *reviewed = atoi(row[5]) ? "Reviewed" : "New";
                int written = snprintf(ptr, remaining, "%s|%s|%s|%s|%s|%s\n",
                    row[0], row[1], row[2], row[3], row[4] ? row[4] : "", reviewed);
                if (written > 0 && written < remaining) { ptr += written; remaining -= written; count++; }
            }
            mysql_free_result(res);
            resp->status = RESP_SUCCESS;
            resp->count = count;
            snprintf(resp->message, sizeof(resp->message), "Found %d feedback(s)", count);
            audit_log(msg->user_id, "VIEW_FEEDBACK", "Viewed customer feedback");
            break;
        }

        case MSG_MARK_FEEDBACK_REVIEWED: {
            // Manager/Admin only
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            int feedback_id;
            sscanf(msg->data, "%d", &feedback_id);
            char upd_query[128];
            snprintf(upd_query, sizeof(upd_query),
                     "UPDATE feedback SET reviewed=1 WHERE id=%d", feedback_id);
            if (mysql_query(conn, upd_query)) {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "DB error marking feedback");
            } else if (mysql_affected_rows(conn) == 0) {
                resp->status = RESP_NOT_FOUND;
                strcpy(resp->message, "Feedback not found");
            } else {
                resp->status = RESP_SUCCESS;
                snprintf(resp->message, sizeof(resp->message), "Feedback #%d marked as reviewed", feedback_id);
                char log_msg[128];
                snprintf(log_msg, sizeof(log_msg), "Marked feedback #%d as reviewed", feedback_id);
                audit_log(msg->user_id, "MARK_FEEDBACK_REVIEWED", log_msg);
            }
            break;
        }

        case MSG_VIEW_ASSIGNED_LOANS: {
            // Employee only
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            char asgn_query[256];
            snprintf(asgn_query, sizeof(asgn_query),
                "SELECT l.loan_id, l.user_id, u.name, l.amount, l.status, l.applied_at "
                "FROM loans l JOIN users u ON l.user_id=u.user_id "
                "WHERE l.assigned_employee_id=%d", msg->user_id);
            if (mysql_query(conn, asgn_query)) {
                resp->status = RESP_FAILURE; strcpy(resp->message, "DB error"); break;
            }
            MYSQL_RES *res = mysql_store_result(conn);
            MYSQL_ROW row;
            int count = 0;
            char *ptr = resp->data;
            int remaining = sizeof(resp->data);
            const char *loan_statuses[] = {"Pending","Assigned","Approved","Rejected"};
            while ((row = mysql_fetch_row(res))) {
                int st = atoi(row[4]);
                const char *st_str = (st>=0&&st<=3) ? loan_statuses[st] : "Unknown";
                int written = snprintf(ptr, remaining, "%s|%s|%s|%s|%s|%s\n",
                    row[0], row[1], row[2], row[3], st_str, row[5] ? row[5] : "");
                if (written > 0 && written < remaining) { ptr += written; remaining -= written; count++; }
            }
            mysql_free_result(res);
            resp->status = RESP_SUCCESS;
            resp->count = count;
            snprintf(resp->message, sizeof(resp->message), "Found %d assigned loan(s)", count);
            audit_log(msg->user_id, "VIEW_ASSIGNED_LOANS", "Viewed assigned loans");
            break;
        }

        case MSG_VIEW_MY_LOANS: {
            // Customer only
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            char ml_query[256];
            snprintf(ml_query, sizeof(ml_query),
                "SELECT loan_id, amount, status, applied_at, processed_at FROM loans WHERE user_id=%d",
                msg->user_id);
            if (mysql_query(conn, ml_query)) {
                resp->status = RESP_FAILURE; strcpy(resp->message, "DB error"); break;
            }
            MYSQL_RES *res = mysql_store_result(conn);
            MYSQL_ROW row;
            int count = 0;
            char *ptr = resp->data;
            int remaining = sizeof(resp->data);
            const char *ml_statuses[] = {"Pending Review","Under Review","Approved","Rejected"};
            while ((row = mysql_fetch_row(res))) {
                int st = atoi(row[2]);
                const char *st_str = (st>=0&&st<=3) ? ml_statuses[st] : "Unknown";
                int written = snprintf(ptr, remaining, "%s|%s|%s|%s|%s\n",
                    row[0], row[1], st_str,
                    row[3] ? row[3] : "", row[4] ? row[4] : "N/A");
                if (written > 0 && written < remaining) { ptr += written; remaining -= written; count++; }
            }
            mysql_free_result(res);
            resp->status = RESP_SUCCESS;
            resp->count = count;
            snprintf(resp->message, sizeof(resp->message), "Found %d loan application(s)", count);
            break;
        }


        case MSG_VIEW_CUSTOMER_TRANSACTIONS: {
            // Employee/Manager only
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            int target_user_id;
            sscanf(msg->data, "%d", &target_user_id);
            // Verify target is a customer
            User target_user;
            if (get_user_by_id(target_user_id, &target_user) < 0) {
                resp->status = RESP_NOT_FOUND;
                strcpy(resp->message, "User not found");
                break;
            }
            if (target_user.role != ROLE_CUSTOMER) {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "User is not a customer");
                break;
            }
            // Get customer's account
            Account customer_acc;
            if (get_account_by_user(target_user_id, &customer_acc) < 0) {
                resp->status = RESP_NOT_FOUND;
                strcpy(resp->message, "Customer account not found");
                break;
            }
            // Build header prefix: name|account_id|balance|
            char *ptr = resp->data;
            int remaining = sizeof(resp->data);
            int written = snprintf(ptr, remaining, "%s|%d|%.2f|",
                target_user.name, customer_acc.account_id, customer_acc.balance);
            if (written > 0 && written < remaining) { ptr += written; remaining -= written; }
            // Query transactions
            char txn_query[256];
            snprintf(txn_query, sizeof(txn_query),
                "SELECT id, type, amount, balance_after, target_account_id, timestamp "
                "FROM transactions WHERE account_id=%d OR target_account_id=%d "
                "ORDER BY id ASC",
                customer_acc.account_id, customer_acc.account_id);
            int count = 0;
            if (mysql_query(conn, txn_query) == 0) {
                MYSQL_RES *res = mysql_store_result(conn);
                MYSQL_ROW row;
                while ((row = mysql_fetch_row(res))) {
                    written = snprintf(ptr, remaining, "%s|%s|%s|%s|%s|%s;",
                        row[0], row[1], row[2], row[3],
                        row[4] ? row[4] : "0", row[5] ? row[5] : "");
                    if (written > 0 && written < remaining) { ptr += written; remaining -= written; count++; }
                }
                mysql_free_result(res);
            }
            resp->status = RESP_SUCCESS;
            resp->count = count;
            snprintf(resp->message, sizeof(resp->message),
                "Found %d transaction(s) for customer %s", count, target_user.name);
            char log_msg[128];
            snprintf(log_msg, sizeof(log_msg), "Viewed transactions for customer ID %d", target_user_id);
            audit_log(msg->user_id, "VIEW_CUSTOMER_TRANSACTIONS", log_msg);
            break;
        }

        case MSG_VIEW_ACCOUNT_DETAILS: {
            // Customer only
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            
            // Get user details
            User user;
            if (get_user_by_id(msg->user_id, &user) < 0) {
                resp->status = RESP_NOT_FOUND;
                strcpy(resp->message, "User not found");
                break;
            }
            
            // Get account details
            Account acc;
            if (get_account_by_user(msg->user_id, &acc) < 0) {
                resp->status = RESP_NOT_FOUND;
                strcpy(resp->message, "Account not found");
                break;
            }
            
            // Format account creation date
            char created_date[20];
            struct tm *tm_info = localtime(&acc.created_at);
            strftime(created_date, sizeof(created_date), "%Y-%m-%d", tm_info);
            
            const char *status = (acc.status == ACCOUNT_ACTIVE) ? "Active" : "Inactive";
            
            snprintf(resp->data, sizeof(resp->data), 
                    "%d|%s|%s|%d|%.2f|%s|%s",
                    user.user_id,
                    user.username,
                    user.name,
                    acc.account_id,
                    acc.balance,
                    status,
                    created_date);
            
            resp->status = RESP_SUCCESS;
            resp->balance = acc.balance;
            strcpy(resp->message, "Account details retrieved");
            break;
        }

        case MSG_TRANSFER: {
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            
            // VALIDATION: Check for negative or zero amount
            if (msg->amount <= 0) {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Invalid amount. Transfer amount must be positive.");
                break;
            }
            
            // VALIDATION: Check minimum amount
            if (msg->amount < MIN_TRANSACTION_AMOUNT) {
                resp->status = RESP_FAILURE;
                snprintf(resp->message, sizeof(resp->message), 
                        "Minimum transfer amount is Rs. %.2f", MIN_TRANSACTION_AMOUNT);
                break;
            }
            
            // VALIDATION: Check maximum amount
            if (msg->amount > MAX_TRANSACTION_AMOUNT) {
                resp->status = RESP_FAILURE;
                snprintf(resp->message, sizeof(resp->message), 
                        "Maximum transfer amount is Rs. %.2f", MAX_TRANSACTION_AMOUNT);
                break;
            }
            
            // VALIDATION: Check target account ID is positive
            if (msg->target_id <= 0) {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Invalid target account ID");
                break;
            }
            
            Account from_acc;
            if (get_account_by_user(msg->user_id, &from_acc) == 0) {
                int result = transfer(from_acc.account_id, msg->target_id, msg->amount);
                if (result == 0) {
                    resp->status = RESP_SUCCESS;
                    snprintf(resp->message, sizeof(resp->message), 
                            "Transferred Rs. %.2f to account %d", msg->amount, msg->target_id);
                    audit_log(msg->user_id, "TRANSFER", resp->message);
                } else if (result == -3) {
                    resp->status = RESP_FAILURE;
                    strcpy(resp->message, "Insufficient funds");
                } else {
                    resp->status = RESP_FAILURE;
                    strcpy(resp->message, "Transfer failed");
                }
            } else {
                resp->status = RESP_NOT_FOUND;
                strcpy(resp->message, "Account not found");
            }
            break;
        }

        case MSG_APPLY_LOAN: {
            if (!validate_session(msg->session_id, msg->user_id)) {
                resp->status = RESP_UNAUTHORIZED;
                strcpy(resp->message, "Invalid session");
                break;
            }
            
            // VALIDATION: Check for negative or zero amount
            if (msg->amount <= 0) {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Invalid amount. Loan amount must be positive.");
                break;
            }
            
            // VALIDATION: Check minimum loan amount
            if (msg->amount < MIN_LOAN_AMOUNT) {
                resp->status = RESP_FAILURE;
                snprintf(resp->message, sizeof(resp->message), 
                        "Minimum loan amount is Rs. %.2f", MIN_LOAN_AMOUNT);
                break;
            }
            
            // VALIDATION: Check maximum loan amount
            if (msg->amount > MAX_LOAN_AMOUNT) {
                resp->status = RESP_FAILURE;
                snprintf(resp->message, sizeof(resp->message), 
                        "Maximum loan amount is Rs. %.2f", MAX_LOAN_AMOUNT);
                break;
            }
            
            Loan loan;
            if (apply_for_loan(msg->user_id, msg->amount, &loan) == 0) {
                resp->status = RESP_SUCCESS;
                snprintf(resp->message, sizeof(resp->message), 
                        "Loan application submitted. Loan ID: %d", loan.loan_id);
                audit_log(msg->user_id, "APPLY_LOAN", resp->message);
            } else {
                resp->status = RESP_FAILURE;
                strcpy(resp->message, "Loan application failed");
            }
            break;
        }



        default:
            resp->status = RESP_FAILURE;
            strcpy(resp->message, "Unknown operation");
            break;


    }

}
