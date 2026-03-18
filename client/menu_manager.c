#include "menu_manager.h"
#include "protocol.h"
#include "util.h"
#include <stdio.h>
#include <string.h>

void manager_menu(int sockfd, int user_id, int session_id) {
    int choice;
    Message msg;
    Response resp;
    
    while (1) {
        print_separator();
        printf("        ►  BRANCH MANAGER DESK  ◄\n");
        print_separator();
        printf("1.  All Customer Accounts\n");
        printf("2.  All Loan Records\n");
        printf("3.  Staff Directory\n");
        printf("4.  Enable Customer Account\n");
        printf("5.  Suspend Customer Account\n");
        printf("6.  Delegate Loan to Staff\n");
        printf("7.  Customer Feedback Inbox\n");
        printf("8.  Update Password\n");
        printf("9.  Sign Out\n");
        printf("10. Exit\n");
        print_separator();
        printf("Select option: ");
        scanf("%d", &choice);
        clear_input_buffer();
        
        memset(&msg, 0, sizeof(Message));
        memset(&resp, 0, sizeof(Response));
        
        msg.user_id = user_id;
        msg.session_id = session_id;
        
        switch (choice) {
            case 1: // View Customer Accounts - NEW
                {
                    msg.type = MSG_VIEW_CUSTOMER_ACCOUNTS;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        printf("\n[ All Customer Accounts ]\n");
                        printf("%-8s %-20s %-25s %-10s %-15s %-12s\n", 
                               "User ID", "Username", "Full Name", "Account ID", "Status", "Balance");
                        printf("------------------------------------------------------------------------------------\n");
                        
                        // Parse and display account data
                        char *line = strtok(resp.data, "\n");
                        while (line != NULL) {
                            int uid, acc_id;
                            char uname[MAX_USERNAME], fname[MAX_NAME], status[20];
                            double balance;
                            
                            if (sscanf(line, "%d|%[^|]|%[^|]|%d|%[^|]|%lf", 
                                      &uid, uname, fname, &acc_id, status, &balance) == 6) {
                                printf("%-8d %-20s %-25s %-10d %-15s Rs. %.2f\n", 
                                       uid, uname, fname, acc_id, status, balance);
                            }
                            line = strtok(NULL, "\n");
                        }
                        printf("------------------------------------------------------------------------------------\n");
                        printf("Total customer accounts: %d\n", resp.count);
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;

            case 2: // View All Loans
                {
                    msg.type = MSG_VIEW_ALL_LOANS;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        if (resp.count == 0) {
                            printf("\n[ Loan Registry - No entries ]\n");
                            printf("No loan applications on record.\n");
                            printf("\n[i] Customers can submit loan requests from their portal.\n");
                        } else {
                            printf("\n[ Loan Registry ]\n");
                            printf("%-8s %-12s %-25s %-12s %-15s\n", 
                                "Loan ID", "Customer ID", "Customer Name", "Amount", "Status");
                            printf("------------------------------------------------------------------------\n");
                            
                            char *line = strtok(resp.data, "\n");
                            while (line != NULL) {
                                int loan_id, cust_id;
                                char cust_name[MAX_NAME], status[20];
                                double amount;
                                
                                if (sscanf(line, "%d|%d|%[^|]|%lf|%s", 
                                        &loan_id, &cust_id, cust_name, &amount, status) == 5) {
                                    printf("%-8d %-12d %-25s Rs. %-8.2f %-15s\n", 
                                        loan_id, cust_id, cust_name, amount, status);
                                }
                                line = strtok(NULL, "\n");
                            }
                            printf("------------------------------------------------------------------------\n");
                            printf("Total loans: %d\n", resp.count);
                        }
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;

            
            case 3: // View All Employees - NEW
                {
                    msg.type = MSG_LIST_EMPLOYEES;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        if (resp.count == 0) {
                            printf("\n[ Staff Directory — No staff found ]\n");
                            printf("No staff members currently on record.\n");
                        } else {
                            printf("\n[ Staff Directory ]\n");
                            printf("%-8s %-20s %-30s %-12s %-10s\n", 
                                   "User ID", "Username", "Full Name", "Role", "Status");
                            printf("--------------------------------------------------------------------------------\n");
                            
                            // Parse and display employee data
                            char *line = strtok(resp.data, "\n");
                            int emp_count = 0, mgr_count = 0;
                            
                            while (line != NULL) {
                                int uid;
                                char uname[MAX_USERNAME], fname[MAX_NAME], role[20], status[20];
                                
                                if (sscanf(line, "%d|%[^|]|%[^|]|%[^|]|%s", 
                                          &uid, uname, fname, role, status) == 5) {
                                    // Highlight active employees
                                    if (strcmp(status, "Active") == 0) {
                                        printf("%-8d %-20s %-30s %-12s %-10s\n", 
                                               uid, uname, fname, role, status);
                                    } else {
                                        printf("%-8d %-20s %-30s %-12s %-10s (Inactive)\n", 
                                               uid, uname, fname, role, status);
                                    }
                                    
                                    if (strcmp(role, "Manager") == 0) {
                                        mgr_count++;
                                    } else {
                                        emp_count++;
                                    }
                                }
                                line = strtok(NULL, "\n");
                            }
                            
                            printf("--------------------------------------------------------------------------------\n");
                            printf("Total: %d employees, %d managers\n", emp_count, mgr_count);
                            printf("\n[i] Refer to these IDs when delegating loans.\n");
                        }
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;
                


            case 4: // Activate Account
                printf("Account ID to enable: ");
                scanf("%d", &msg.target_id);
                clear_input_buffer();
                
                msg.type = MSG_ACTIVATE_ACCOUNT;
                send_message(sockfd, &msg);
                receive_response(sockfd, &resp);
                
                if (resp.status == RESP_SUCCESS) {
                    printf("\n %s\n", resp.message);
                } else {
                    printf("\n Error: %s\n", resp.message);
                }
                break;
                
            case 5: // Deactivate Account
                printf("Account ID to suspend: ");
                scanf("%d", &msg.target_id);
                clear_input_buffer();
                
                msg.type = MSG_DEACTIVATE_ACCOUNT;
                send_message(sockfd, &msg);
                receive_response(sockfd, &resp);
                
                if (resp.status == RESP_SUCCESS) {
                    printf("\n %s\n", resp.message);
                } else {
                    printf("\n Error: %s\n", resp.message);
                }
                break;
                
            case 6: // Assign Loan to Employee
                {
                    char view_list;
                    
                    printf("\n[ Delegate Loan to Staff ]\n");
                    printf("Show pending loans? (y/n): ");
                    scanf("%c", &view_list);
                    clear_input_buffer();
                    
                    // View pending loans if requested
                    if (view_list == 'y' || view_list == 'Y') {
                        Message list_msg = {0};
                        Response list_resp = {0};
                        
                        list_msg.user_id = user_id;
                        list_msg.session_id = session_id;
                        list_msg.type = MSG_VIEW_PENDING_LOANS;
                        
                        send_message(sockfd, &list_msg);
                        receive_response(sockfd, &list_resp);
                        
                        if (list_resp.status == RESP_SUCCESS) {
                            if (list_resp.count == 0) {
                                printf("\n[i] No pending loans to delegate.\n");
                                break;
                            }
                            
                            printf("\n[ Pending Loan Queue ]\n");
                            printf("%-8s %-12s %-25s %-12s %-12s %-20s\n", 
                                "Loan ID", "Customer ID", "Customer Name", "Amount", "Status", "Assigned To");
                            printf("----------------------------------------------------------------------------------------\n");
                            
                            // Parse and display loan data
                            char *line = strtok(list_resp.data, "\n");
                            while (line != NULL) {
                                int loan_id, cust_id;
                                char cust_name[MAX_NAME], status[20], assigned_to[MAX_NAME];
                                double amount;
                                
                                if (sscanf(line, "%d|%d|%[^|]|%lf|%[^|]|%[^\n]", 
                                        &loan_id, &cust_id, cust_name, &amount, status, assigned_to) == 6) {
                                    printf("%-8d %-12d %-25s Rs. %-8.2f %-12s %-20s\n", 
                                        loan_id, cust_id, cust_name, amount, status, assigned_to);
                                }
                                line = strtok(NULL, "\n");
                            }
                            printf("----------------------------------------------------------------------------------------\n");
                            printf("Total pending loans: %d\n\n", list_resp.count);
                        } else {
                            printf("Could not fetch loan list.\n\n");
                        }
                    }
                    
                    // Now view available employees
                    printf("\nShow available staff? (y/n): ");
                    scanf("%c", &view_list);
                    clear_input_buffer();
                    
                    if (view_list == 'y' || view_list == 'Y') {
                        Message emp_msg = {0};
                        Response emp_resp = {0};
                        
                        emp_msg.user_id = user_id;
                        emp_msg.session_id = session_id;
                        emp_msg.type = MSG_LIST_EMPLOYEES;
                        
                        send_message(sockfd, &emp_msg);
                        receive_response(sockfd, &emp_resp);
                        
                        if (emp_resp.status == RESP_SUCCESS) {
                            printf("\n[ Available Staff ]\n");
                            printf("%-8s %-20s %-30s\n", "Emp ID", "Username", "Full Name");
                            printf("----------------------------------------------------------\n");
                            
                            char *line = strtok(emp_resp.data, "\n");
                            while (line != NULL) {
                                int emp_id;
                                char uname[MAX_USERNAME], fname[MAX_NAME], role[20], status[20];
                                
                                if (sscanf(line, "%d|%[^|]|%[^|]|%[^|]|%s", 
                                        &emp_id, uname, fname, role, status) == 5) {
                                    if (strcmp(status, "Active") == 0) {
                                        printf("%-8d %-20s %-30s\n", emp_id, uname, fname);
                                    }
                                }
                                line = strtok(NULL, "\n");
                            }
                            printf("----------------------------------------------------------\n\n");
                        }
                    }
                    
                    int loan_id, emp_id;
                    printf("Loan ID  : ");
                    scanf("%d", &loan_id);
                    printf("Staff ID : ");
                    scanf("%d", &emp_id);
                    clear_input_buffer();
                    
                    if (loan_id <= 0 || emp_id <= 0) {
                        printf("\n[!] Invalid loan ID or staff ID.\n");
                        break;
                    }
                    
                    snprintf(msg.data, sizeof(msg.data), "%d:%d", loan_id, emp_id);
                    msg.type = MSG_ASSIGN_LOAN;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        printf("\n[+] %s\n", resp.message);
                        printf("  Loan #%d delegated to Staff #%d\n", loan_id, emp_id);
                        printf("  The staff member can now review and action this application.\n");
                    } else {
                        printf("\n[X] %s\n", resp.message);
                    }
                }
                break;

                
            case 7: // Review Customer Feedback
                {
                    msg.type = MSG_VIEW_ALL_FEEDBACK;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        if (resp.count == 0) {
                            printf("\n[ Feedback Inbox — Empty ]\n");
                            printf("No customer feedback submitted yet.\n");
                            printf("\n[i] Customers submit feedback from their portal.\n");
                        } else {
                            printf("\n[ Feedback Inbox ]\n");
                            printf("%-4s %-12s %-20s %-40s %-16s %-10s\n", 
                                "ID", "Customer ID", "Customer Name", "Feedback Message", "Submitted", "Status");
                            printf("----------------------------------------------------------------------------------------------------\n");
                            
                            // Parse and display feedback data
                            char *line = strtok(resp.data, "\n");
                            int new_count = 0, reviewed_count = 0;
                            
                            while (line != NULL) {
                                int fb_id, cust_id;
                                char cust_name[MAX_NAME], message[500], date_str[20], status[20];
                                
                                if (sscanf(line, "%d|%d|%[^|]|%[^|]|%[^|]|%s", 
                                        &fb_id, &cust_id, cust_name, message, date_str, status) == 6) {
                                    
                                    // Truncate long messages for display
                                    char display_msg[41];
                                    strncpy(display_msg, message, 40);
                                    display_msg[40] = '\0';
                                    if (strlen(message) > 40) {
                                        strcat(display_msg, "...");
                                    }
                                    
                                    printf("%-4d %-12d %-20s %-40s %-16s ", 
                                        fb_id, cust_id, cust_name, display_msg, date_str);
                                    
                                    if (strcmp(status, "New") == 0) {
                                        printf("%-10s \n", status);
                                        new_count++;
                                    } else {
                                        printf("%-10s \n", status);
                                        reviewed_count++;
                                    }
                                }
                                line = strtok(NULL, "\n");
                            }
                            
                            printf("----------------------------------------------------------------------------------------------------\n");
                            printf("Total: %d feedback(s) | %d new | %d reviewed\n", 
                                resp.count, new_count, reviewed_count);
                            
                            if (new_count > 0) {
                                // Ask if manager wants to mark any as reviewed
                                char mark_reviewed;
                                printf("Mark a feedback item as reviewed? (y/n): ");
                                scanf("%c", &mark_reviewed);
                                clear_input_buffer();
                                
                                if (mark_reviewed == 'y' || mark_reviewed == 'Y') {
                                    int feedback_id;
                                    printf("Feedback ID: ");
                                    scanf("%d", &feedback_id);
                                    clear_input_buffer();
                                    
                                    Message mark_msg = {0};
                                    Response mark_resp = {0};
                                    
                                    mark_msg.user_id = user_id;
                                    mark_msg.session_id = session_id;
                                    mark_msg.type = MSG_MARK_FEEDBACK_REVIEWED;
                                    snprintf(mark_msg.data, sizeof(mark_msg.data), "%d", feedback_id);
                                    
                                    send_message(sockfd, &mark_msg);
                                    receive_response(sockfd, &mark_resp);
                                    
                                    if (mark_resp.status == RESP_SUCCESS) {
                                        printf("\n[+] %s\n", mark_resp.message);
                                    } else {
                                        printf("\n[X] %s\n", mark_resp.message);
                                    }
                                }
                            }
                        }
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;

                
            case 8: // Change Password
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
                
            case 9: // Logout
                msg.type = MSG_LOGOUT;
                send_message(sockfd, &msg);
                receive_response(sockfd, &resp);
                printf("\n[+] Signed out successfully.\n");
                return;
                
            case 10: // Exit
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
