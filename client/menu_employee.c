#include "menu_employee.h"
#include "protocol.h"
#include "util.h"
#include <stdio.h>
#include <string.h>

void employee_menu(int sockfd, int user_id, int session_id) {
    int choice;
    Message msg;
    Response resp;
    
    while (1) {
        print_separator();
        printf("         ►  STAFF PORTAL  ◄\n");
        print_separator();
        printf("1. Register New Customer\n");
        printf("2. Edit Customer Profile\n");
        printf("3. My Assigned Loans\n");
        printf("4. Review Loan Application\n");
        printf("5. Customer Transaction Log\n");
        printf("6. Update Password\n");
        printf("7. Sign Out\n");
        printf("8. Exit\n");
        print_separator();
        printf("Select option: ");
        scanf("%d", &choice);
        clear_input_buffer();
        
        memset(&msg, 0, sizeof(Message));
        memset(&resp, 0, sizeof(Response));
        
        msg.user_id = user_id;
        msg.session_id = session_id;
        
        switch (choice) {
            case 1: // Add Customer
                {
                    char username[MAX_USERNAME], password[MAX_PASSWORD], name[MAX_NAME];
                    printf("Username  : ");
                    fgets(username, sizeof(username), stdin);
                    username[strcspn(username, "\n")] = 0;
                    
                    printf("Password  : ");
                    fgets(password, sizeof(password), stdin);
                    password[strcspn(password, "\n")] = 0;
                    
                    printf("Full Name : ");
                    fgets(name, sizeof(name), stdin);
                    name[strcspn(name, "\n")] = 0;
                    
                    snprintf(msg.data, sizeof(msg.data), "%s:%s:%s", username, password, name);
                    msg.type = MSG_ADD_CUSTOMER;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        printf("\n %s\n", resp.message);
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;
                
            case 2: // Modify Customer Details
                {
                    int customer_id, field_choice;
                    char new_value[256];
                    char view_list;
                    
                    printf("\n[ Edit Customer Profile ]\n");
                    printf("Show customer list? (y/n): ");
                    scanf("%c", &view_list);
                    clear_input_buffer();
                    
                    // View customer list if requested
                    if (view_list == 'y' || view_list == 'Y') {
                        Message list_msg = {0};
                        Response list_resp = {0};
                        
                        list_msg.user_id = user_id;
                        list_msg.session_id = session_id;
                        list_msg.type = MSG_LIST_CUSTOMERS;
                        
                        send_message(sockfd, &list_msg);
                        receive_response(sockfd, &list_resp);
                        
                        if (list_resp.status == RESP_SUCCESS) {
                            printf("\n[ Customer Directory ]\n");
                            printf("%-8s %-20s %-30s %-10s\n", 
                                "User ID", "Username", "Full Name", "Status");
                            printf("--------------------------------------------------------------------\n");
                            
                            // Parse and display customer data
                            char *line = strtok(list_resp.data, "\n");
                            while (line != NULL) {
                                int uid;
                                char uname[MAX_USERNAME], fname[MAX_NAME], status[20];
                                sscanf(line, "%d|%[^|]|%[^|]|%s", &uid, uname, fname, status);
                                printf("%-8d %-20s %-30s %-10s\n", uid, uname, fname, status);
                                line = strtok(NULL, "\n");
                            }
                            printf("--------------------------------------------------------------------\n");
                            printf("Total customers: %d\n\n", list_resp.count);
                        } else {
                            printf("Could not load customer list.\n\n");
                        }
                    }
                    
                    printf("Enter Customer ID: ");
                    scanf("%d", &customer_id);
                    clear_input_buffer();
                    
                    if (customer_id <= 0) {
                        printf("\n[!] Invalid customer ID.\n");
                        break;
                    }
                    
                    printf("\nSelect field to modify:\n");
                    printf("1. Full Name\n");
                    printf("2. Username\n");
                    printf("3. Password\n");
                    printf("4. Activate Account\n");
                    printf("5. Deactivate Account\n");
                    printf("Enter choice (1-5): ");
                    scanf("%d", &field_choice);
                    clear_input_buffer();
                    
                    if (field_choice < 1 || field_choice > 5) {
                        printf("\n[!] Invalid selection.\n");
                        break;
                    }
                    
                    // For options 4 and 5, no additional input needed
                    if (field_choice == 4 || field_choice == 5) {
                        strcpy(new_value, "");
                    } else {
                        // Get new value for fields 1, 2, 3
                        switch (field_choice) {
                            case 1:
                                printf("Enter new full name: ");
                                break;
                            case 2:
                                printf("Enter new username: ");
                                break;
                            case 3:
                                printf("Enter new password: ");
                                break;
                        }
                        fgets(new_value, sizeof(new_value), stdin);
                        new_value[strcspn(new_value, "\n")] = 0;
                        
                        // Validation
                        if (strlen(new_value) < 2) {
                            printf("\n Value too short (minimum 2 characters)\n");
                            break;
                        }
                        
                        if (field_choice == 2 && strlen(new_value) < 3) {
                            printf("\n Username must be at least 3 characters\n");
                            break;
                        }
                        
                        if (field_choice == 3 && strlen(new_value) < 6) {
                            printf("\n Password must be at least 6 characters\n");
                            break;
                        }
                    }
                    
                    // Pack data: customer_id:field_choice:new_value
                    snprintf(msg.data, sizeof(msg.data), "%d:%d:%s", 
                            customer_id, field_choice, new_value);
                    
                    msg.type = MSG_MODIFY_CUSTOMER;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        printf("\n✓ %s\n", resp.message);
                        
                        const char *fields[] = {"", "Full Name", "Username", "Password", 
                                            "Account Status (Activated)", "Account Status (Deactivated)"};
                        printf("  Field Modified: %s\n", fields[field_choice]);
                        if (field_choice <= 3) {
                            printf("  New Value: %s\n", new_value);
                        }
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;

                
            case 3: // View Assigned Loans
                {
                    msg.type = MSG_VIEW_ASSIGNED_LOANS;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        if (resp.count == 0) {
                            printf("\n[ My Assigned Loans ]\n");
                            printf("No loans are currently assigned to you.\n");
                            printf("\n[i] Your manager will assign pending applications to you.\n");
                            printf("    Check back later.\n");
                        } else {
                            printf("\n[ My Assigned Loans ]\n");
                            printf("%-8s %-12s %-25s %-12s %-12s %-12s\n", 
                                "Loan ID", "Customer ID", "Customer Name", "Amount", "Status", "Applied On");
                            printf("--------------------------------------------------------------------------------------------\n");
                            
                            // Parse and display loan data
                            char *line = strtok(resp.data, "\n");
                            int pending_count = 0, processed_count = 0;
                            
                            while (line != NULL) {
                                int loan_id, cust_id;
                                char cust_name[MAX_NAME], status[20], date_str[20];
                                double amount;
                                
                                if (sscanf(line, "%d|%d|%[^|]|%lf|%[^|]|%s", 
                                        &loan_id, &cust_id, cust_name, &amount, status, date_str) == 6) {
                                    
                                    printf("%-8d %-12d %-25s Rs. %-8.2f %-12s %-12s", 
                                        loan_id, cust_id, cust_name, amount, status, date_str);
                                    
                                    // Add indicator for pending loans
                                    if (strcmp(status, "Assigned") == 0) {
                                        printf("  NEEDS REVIEW");
                                        pending_count++;
                                    } else {
                                        processed_count++;
                                    }
                                    printf("\n");
                                }
                                line = strtok(NULL, "\n");
                            }
                            
                            printf("--------------------------------------------------------------------------------------------\n");
                            printf("Total: %d loans assigned | %d pending review | %d processed\n", 
                                resp.count, pending_count, processed_count);
                            
                            if (pending_count > 0) {
                                printf("\n[i] Use option 4 to approve or reject pending loans.\n");
                            }
                        }
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;

                
            case 4: // Process Loan
                {
                    int loan_id, decision;
                    printf("Loan ID   : ");
                    scanf("%d", &loan_id);
                    printf("Decision (2=Approve, 3=Reject): ");
                    scanf("%d", &decision);
                    clear_input_buffer();
                    
                    snprintf(msg.data, sizeof(msg.data), "%d:%d", loan_id, decision);
                    msg.type = MSG_PROCESS_LOAN;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        printf("\n %s\n", resp.message);
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;
                
            case 5: // View Customer Transactions
                {
                    char view_customers;
                    int customer_user_id;
                    
                    printf("\n[ Customer Transaction Log ]\n");
                    printf("Show customer list? (y/n): ");
                    scanf("%c", &view_customers);
                    clear_input_buffer();
                    
                    // View customer list if requested
                    if (view_customers == 'y' || view_customers == 'Y') {
                        Message list_msg = {0};
                        Response list_resp = {0};
                        
                        list_msg.user_id = user_id;
                        list_msg.session_id = session_id;
                        list_msg.type = MSG_LIST_CUSTOMERS;
                        
                        send_message(sockfd, &list_msg);
                        receive_response(sockfd, &list_resp);
                        
                        if (list_resp.status == RESP_SUCCESS) {
                            printf("\n[ Customer Directory ]\n");
                            printf("%-8s %-20s %-30s\n", 
                                "User ID", "Username", "Full Name");
                            printf("----------------------------------------------------------\n");
                            
                            char *line = strtok(list_resp.data, "\n");
                            while (line != NULL) {
                                int uid;
                                char uname[MAX_USERNAME], fname[MAX_NAME], status[20];
                                
                                if (sscanf(line, "%d|%[^|]|%[^|]|%s", 
                                        &uid, uname, fname, status) == 4) {
                                    if (strcmp(status, "Active") == 0) {
                                        printf("%-8d %-20s %-30s\n", uid, uname, fname);
                                    }
                                }
                                line = strtok(NULL, "\n");
                            }
                            printf("----------------------------------------------------------\n\n");
                        }
                    }
                    
                    printf("Customer User ID: ");
                    scanf("%d", &customer_user_id);
                    clear_input_buffer();
                    
                    if (customer_user_id <= 0) {
                        printf("\n[!] Invalid customer ID.\n");
                        break;
                    }
                    
                    snprintf(msg.data, sizeof(msg.data), "%d", customer_user_id);
                    msg.type = MSG_VIEW_CUSTOMER_TRANSACTIONS;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        // Parse customer info from first part
                        char customer_name[MAX_NAME];
                        int account_id;
                        double current_balance;
                        char *data_ptr = resp.data;
                        
                        sscanf(data_ptr, "%[^|]|%d|%lf|", customer_name, &account_id, &current_balance);
                        
                        printf("\n========================================\n");
                        printf("       CUSTOMER LEDGER\n");
                        printf("========================================\n");
                        printf("Customer: %s\n", customer_name);
                        printf("Account ID: %d\n", account_id);
                        printf("Current Balance: Rs. %.2f\n", current_balance);
                        printf("========================================\n\n");
                        
                        if (resp.count == 0) {
                            printf("No transaction records found for this customer.\n");
                        } else {
                            printf("--- Transaction Log ---\n");
                            printf("%-6s %-15s %-12s %-12s %-12s %-16s\n", 
                                "TXN ID", "Type", "Amount", "Balance", "Target Acc", "Date & Time");
                            printf("--------------------------------------------------------------------------------\n");
                            
                            // Skip to transaction data (after first |)
                            char *txn_data = strchr(data_ptr, '|');
                            if (txn_data) {
                                txn_data = strchr(txn_data + 1, '|');
                                if (txn_data) {
                                    txn_data = strchr(txn_data + 1, '|');
                                    if (txn_data) {
                                        txn_data++; // Move past the last |
                                        
                                        // Parse transactions (separated by ;)
                                        char *txn = strtok(txn_data, ";");
                                        while (txn != NULL) {
                                            int txn_id, target;
                                            char type[20], date_str[20];
                                            double amount, balance;
                                            
                                            if (sscanf(txn, "%d|%[^|]|%lf|%lf|%d|%[^\n]", 
                                                    &txn_id, type, &amount, &balance, &target, date_str) == 6) {
                                                
                                                printf("%-6d %-15s Rs. %-8.2f Rs. %-8.2f ", 
                                                    txn_id, type, amount, balance);
                                                
                                                if (target > 0) {
                                                    printf("%-12d ", target);
                                                } else {
                                                    printf("%-12s ", "N/A");
                                                }
                                                
                                                printf("%-16s\n", date_str);
                                            }
                                            txn = strtok(NULL, ";");
                                        }
                                    }
                                }
                            }
                            
                            printf("--------------------------------------------------------------------------------\n");
                            printf("Total Transactions: %d\n", resp.count);
                        }
                        
                        printf("\n[i] This log shows all deposits, withdrawals, and transfers for this customer.\n");
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;

                
            case 6: // Change Password
                {
                    char old_pass[MAX_PASSWORD], new_pass[MAX_PASSWORD];
                    printf("Enter old password: ");
                    fgets(old_pass, sizeof(old_pass), stdin);
                    old_pass[strcspn(old_pass, "\n")] = 0;
                    
                    printf("Enter new password: ");
                    fgets(new_pass, sizeof(new_pass), stdin);
                    new_pass[strcspn(new_pass, "\n")] = 0;
                    
                    snprintf(msg.data, sizeof(msg.data), "%s:%s", old_pass, new_pass);
                    msg.type = MSG_CHANGE_PASSWORD;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        printf("\n %s\n", resp.message);
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;
                
            case 7: // Logout
                msg.type = MSG_LOGOUT;
                send_message(sockfd, &msg);
                receive_response(sockfd, &resp);
                printf("\n[+] Signed out successfully.\n");
                return;
                
            case 8: // Exit
                msg.type = MSG_LOGOUT;
                send_message(sockfd, &msg);
                receive_response(sockfd, &resp);
                printf("\n Thank you. Goodbye!\n");
                return;
                
            default:
                printf("\n[!] Invalid option.\n");
        }
        
        printf("\n[Enter] to continue...");
        getchar();
    }
}
