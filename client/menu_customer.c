#include "menu_customer.h"
#include "protocol.h"
#include "util.h"
#include <stdio.h>
#include <string.h>

void customer_menu(int sockfd, int user_id, int session_id) {
    int choice;
    Message msg;
    Response resp;
    
    while (1) {
        print_separator();
        printf("        ►  MY ACCOUNT  ◄\n");
        print_separator();
        printf("1.  Account Overview\n");
        printf("2.  Check Balance\n");
        printf("3.  Deposit Funds\n");
        printf("4.  Withdraw Funds\n");
        printf("5.  Send Money\n");
        printf("6.  Request a Loan\n");
        printf("7.  My Loan Status\n");
        printf("8.  Transaction Statement\n");
        printf("9.  Leave Feedback\n");
        printf("10. Update Password\n");
        printf("11. Sign Out\n");
        printf("12. Exit\n");
        print_separator();
        printf("Select option: ");
        scanf("%d", &choice);
        clear_input_buffer();
        
        memset(&msg, 0, sizeof(Message));
        memset(&resp, 0, sizeof(Response));
        
        msg.user_id = user_id;
        msg.session_id = session_id;
        
        switch (choice) {
            case 1: // View Account Details 
                {
                    msg.type = MSG_VIEW_ACCOUNT_DETAILS;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        int uid, acc_id;
                        char username[MAX_USERNAME], name[MAX_NAME], status[20], created[20];
                        double balance;
                        
                        sscanf(resp.data, "%d|%[^|]|%[^|]|%d|%lf|%[^|]|%s",
                              &uid, username, name, &acc_id, &balance, status, created);
                        
                        printf("\n");
                        print_separator();
                        printf("       ACCOUNT OVERVIEW\n");
                        print_separator();
                        printf("Holder Name      : %s\n", name);
                        printf("Username         : %s\n", username);
                        printf("User ID          : %d\n", uid);
                        printf("Account No.      : %d\n", acc_id);
                        printf("Available Balance: Rs. %.2f\n", balance);
                        printf("Account Status   : %s\n", status);
                        printf("Member Since     : %s\n", created);
                        print_separator();
                        printf("\n[i] Account No. %d is used to receive transfers.\n", acc_id);
                        printf("    Share this with anyone who wants to send you money.\n");
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;

            case 2: // View Balance
                msg.type = MSG_VIEW_BALANCE;
                send_message(sockfd, &msg);
                receive_response(sockfd, &resp);
                
                if (resp.status == RESP_SUCCESS) {
                    printf("\n Current Balance: Rs. %.2f\n", resp.balance);
                } else {
                    printf("\n[X] %s\n", resp.message);
                }
                break;
                
            case 3: // Deposit
                {
                    double amount;
                    printf("\n[ Deposit Funds ]\n");
                    printf("Amount to deposit: Rs. ");
                    
                    if (scanf("%lf", &amount) != 1) {
                        clear_input_buffer();
                        printf("\n Invalid input. Please enter a valid number.\n");
                        break;
                    }
                    clear_input_buffer();
                    
                    // CLIENT-SIDE VALIDATION
                    if (amount <= 0) {
                        printf("\n Invalid amount. Deposit amount must be positive.\n");
                        printf("   Please enter a value greater than Rs. 0.00\n");
                        break;
                    }
                    
                    if (amount < MIN_TRANSACTION_AMOUNT) {
                        printf("\n Amount too small. Minimum deposit is Rs. %.2f\n", 
                            MIN_TRANSACTION_AMOUNT);
                        break;
                    }
                    
                    if (amount > MAX_TRANSACTION_AMOUNT) {
                        printf("\n Amount too large. Maximum deposit is Rs. %.2f\n", 
                            MAX_TRANSACTION_AMOUNT);
                        printf("   For larger amounts, please visit us at a branch.\n");
                        break;
                    }
                    
                    msg.amount = amount;
                    msg.type = MSG_DEPOSIT;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        printf("\n %s\n", resp.message);
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;


            case 4: // Withdraw
                {
                    double amount;
                    printf("\n[ Withdraw Funds ]\n");
                    printf("Amount to withdraw: Rs. ");
                    
                    if (scanf("%lf", &amount) != 1) {
                        clear_input_buffer();
                        printf("\n Invalid input. Please enter a valid number.\n");
                        break;
                    }
                    clear_input_buffer();
                    
                    // CLIENT-SIDE VALIDATION
                    if (amount <= 0) {
                        printf("\n Invalid amount. Withdrawal amount must be positive.\n");
                        printf("   Please enter a value greater than Rs. 0.00\n");
                        break;
                    }
                    
                    if (amount < MIN_TRANSACTION_AMOUNT) {
                        printf("\n Amount too small. Minimum withdrawal is Rs. %.2f\n", 
                            MIN_TRANSACTION_AMOUNT);
                        break;
                    }
                    
                    if (amount > MAX_TRANSACTION_AMOUNT) {
                        printf("\n Amount too large. Maximum withdrawal is Rs. %.2f\n", 
                            MAX_TRANSACTION_AMOUNT);
                        printf("   For larger amounts, please visit the branch.\n");
                        break;
                    }
                    
                    msg.amount = amount;
                    msg.type = MSG_WITHDRAW;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        printf("\n %s\n", resp.message);
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;

                
            case 5: // Transfer 
                {
                    int target_account_id;
                    double amount;
                    
                    printf("\n[ Send Money ]\n");
                    printf("Recipient account no.: ");
                    
                    if (scanf("%d", &target_account_id) != 1) {
                        clear_input_buffer();
                        printf("\n Invalid input. Please enter a valid account number.\n");
                        break;
                    }
                    clear_input_buffer();
                    
                    // VALIDATION: Check target account ID
                    if (target_account_id <= 0) {
                        printf("\n Invalid account number. Account number must be positive.\n");
                        break;
                    }
                    
                    printf("Enter transfer amount: Rs. ");
                    if (scanf("%lf", &amount) != 1) {
                        clear_input_buffer();
                        printf("\n Invalid input. Please enter a valid number.\n");
                        break;
                    }
                    clear_input_buffer();
                    
                    // CLIENT-SIDE VALIDATION
                    if (amount <= 0) {
                        printf("\n Invalid amount. Transfer amount must be positive.\n");
                        printf("   Please enter a value greater than Rs. 0.00\n");
                        break;
                    }
                    
                    if (amount < MIN_TRANSACTION_AMOUNT) {
                        printf("\n Amount too small. Minimum transfer is Rs. %.2f\n", 
                            MIN_TRANSACTION_AMOUNT);
                        break;
                    }
                    
                    if (amount > MAX_TRANSACTION_AMOUNT) {
                        printf("\n Amount too large. Maximum transfer is Rs. %.2f\n", 
                            MAX_TRANSACTION_AMOUNT);
                        printf("   For larger amounts, please visit the branch.\n");
                        break;
                    }
                    
                    msg.type = MSG_TRANSFER;
                    msg.target_id = target_account_id;
                    msg.amount = amount;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        printf("\n %s\n", resp.message);
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;

                
            case 6: // Apply for Loan
                {
                    double loan_amount;
                    printf("\n[ Request a Loan ]\n");
                    printf("Eligible range   : Rs. %.2f - Rs. %.2f\n",
                        MIN_LOAN_AMOUNT, MAX_LOAN_AMOUNT);
                    printf("Loan amount (Rs.): ");
                    
                    if (scanf("%lf", &loan_amount) != 1) {
                        clear_input_buffer();
                        printf("\n Invalid input. Please enter a valid number.\n");
                        break;
                    }
                    clear_input_buffer();
                    
                    // CLIENT-SIDE VALIDATION
                    if (loan_amount <= 0) {
                        printf("\n Invalid amount. Loan amount must be positive.\n");
                        printf("   Please enter a value greater than Rs. 0.00\n");
                        break;
                    }
                    
                    if (loan_amount < MIN_LOAN_AMOUNT) {
                        printf("\n Loan amount too small.\n");
                        printf("   Minimum loan amount is Rs. %.2f\n", MIN_LOAN_AMOUNT);
                        break;
                    }
                    
                    if (loan_amount > MAX_LOAN_AMOUNT) {
                        printf("\n Loan amount exceeds maximum limit.\n");
                        printf("   Maximum loan amount is Rs. %.2f\n", MAX_LOAN_AMOUNT);
                        printf("   Please contact the branch for higher amounts.\n");
                        break;
                    }
                    
                    // Confirmation
                    char confirm;
                    printf("\nLoan request amount: Rs. %.2f\n", loan_amount);
                    printf("Submit this request? (y/n): ");
                    scanf("%c", &confirm);
                    clear_input_buffer();
                    
                    if (confirm != 'y' && confirm != 'Y') {
                        printf("\n[i] Loan request discarded.\n");
                        break;
                    }
                    
                    msg.amount = loan_amount;
                    msg.type = MSG_APPLY_LOAN;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        printf("\n[+] %s\n", resp.message);
                        printf("    We'll notify you once the review is complete.\n");
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;


            case 7: // View My Loans 
                {
                    msg.type = MSG_VIEW_MY_LOANS;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        if (resp.count == 0) {
                            printf("\n[ My Loans ]\n");
                            printf("No loan records found.\n");
                            printf("\n[i] Use option 6 to submit a loan request.\n");
                        } else {
                            printf("\n[ My Loans ]\n");
                            printf("%-8s %-12s %-15s %-12s %-12s\n", 
                                   "Loan ID", "Amount", "Status", "Applied On", "Processed On");
                            printf("---------------------------------------------------------------\n");
                            
                            char *line = strtok(resp.data, "\n");
                            int pending = 0, approved = 0, rejected = 0;
                            
                            while (line != NULL) {
                                int loan_id;
                                char status[20], applied[20], processed[20];
                                double amount;
                                
                                if (sscanf(line, "%d|%lf|%[^|]|%[^|]|%s", 
                                          &loan_id, &amount, status, applied, processed) == 5) {
                                    
                                    printf("%-8d Rs. %-8.2f %-15s %-12s %-12s", 
                                           loan_id, amount, status, applied, processed);
                                    
                                    // status indicators
                                    if (strstr(status, "Pending") || strstr(status, "Under Review")) {
                                        pending++;
                                    } else if (strstr(status, "Approved")) {
                                        approved++;
                                    } else if (strstr(status, "Rejected")) {
                                        rejected++;
                                    }
                                    printf("\n");
                                }
                                line = strtok(NULL, "\n");
                            }
                            
                            printf("---------------------------------------------------------------\n");
                            printf("Total: %d | Pending: %d | Approved: %d | Rejected: %d\n", 
                                   resp.count, pending, approved, rejected);
                            
                            if (approved > 0) {
                                printf("[i] Approved loans have been credited to your account.\n");
                            }
                            if (pending > 0) {
                                printf("[i] Your loan request is currently under review.\n");
                            }
                        }
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;


                
            case 8: // Transaction History 
                {
                    // Get account ID
                    Message acc_msg = {0};
                    Response acc_resp = {0};
                    
                    acc_msg.user_id = user_id;
                    acc_msg.session_id = session_id;
                    acc_msg.type = MSG_VIEW_ACCOUNT_DETAILS;
                    
                    send_message(sockfd, &acc_msg);
                    receive_response(sockfd, &acc_resp);
                    
                    int my_account_id = 0;
                    if (acc_resp.status == RESP_SUCCESS) {
                        int uid;
                        char username[MAX_USERNAME], name[MAX_NAME], status[20], created[20];
                        double balance;
                        sscanf(acc_resp.data, "%d|%[^|]|%[^|]|%d|%lf|%[^|]|%s",
                            &uid, username, name, &my_account_id, &balance, status, created);
                    }
                    
                    msg.type = MSG_VIEW_TRANSACTIONS;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        printf("\n[ Transaction Statement ]\n");
                        
                        if (resp.count == 0) {
                            printf("No transactions on record.\n");
                        } else {
                            printf("%-6s %-15s %-12s %-15s %-12s\n", 
                                "TXN ID", "Type", "Amount", "Balance After", "Other Party");
                            printf("--------------------------------------------------------------------\n");
                            
                            // Parse transaction data
                            char *line = strtok(resp.data, "\n");
                            
                            while (line != NULL) {
                                int txn_id, target_acc;
                                char type[20];
                                double amount, balance;
                                
                                if (sscanf(line, "%d|%[^|]|%lf|%lf|%d", 
                                        &txn_id, type, &amount, &balance, &target_acc) >= 4) {
                                    
                                    // Determine if this transaction is from our perspective
                                    char display_type[20];
                                    int other_party = 0;
                                    
                                    if (strcmp(type, "DEPOSIT") == 0) {
                                        strcpy(display_type, "DEPOSIT");
                                    } else if (strcmp(type, "WITHDRAW") == 0) {
                                        strcpy(display_type, "WITHDRAW");
                                    } else if (strcmp(type, "TRANSFER_OUT") == 0) {
                                        strcpy(display_type, "TRANSFER_OUT");
                                        other_party = target_acc;
                                    } else if (strcmp(type, "TRANSFER_IN") == 0) {
                                        strcpy(display_type, "TRANSFER_IN");
                                        other_party = target_acc;
                                    }
                                    
                                    // Display transaction
                                    printf("%-6d %-15s Rs. %-8.2f Rs. %-11.2f ", 
                                        txn_id, display_type, amount, balance);
                                    
                                    if (other_party > 0) {
                                        printf("Acc: %-8d", other_party);
                                    } else {
                                        printf("%-12s", "N/A");
                                    }
                                    printf("\n");
                                }
                                line = strtok(NULL, "\n");
                            }
                            
                            printf("--------------------------------------------------------------------\n");
                            printf("Total Transactions: %d\n", resp.count);
                        }
                    } else {
                        printf("\n Error: %s\n", resp.message);
                    }
                }
                break;

                
            case 9: // Add Feedback
                printf("Leave your feedback: ");
                fgets(msg.data, sizeof(msg.data), stdin);
                msg.data[strcspn(msg.data, "\n")] = 0;
                
                msg.type = MSG_ADD_FEEDBACK;
                send_message(sockfd, &msg);
                receive_response(sockfd, &resp);
                
                if (resp.status == RESP_SUCCESS) {
                    printf("\n %s\n", resp.message);
                } else {
                    printf("\n Error: %s\n", resp.message);
                }
                break;
                
            case 10: // Change Password
                {
                    char old_pass[MAX_PASSWORD], new_pass[MAX_PASSWORD];
                    printf("Current password : ");
                    fgets(old_pass, sizeof(old_pass), stdin);
                    old_pass[strcspn(old_pass, "\n")] = 0;
                    
                    printf("New password     : ");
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
                
            case 11: // Logout
                msg.type = MSG_LOGOUT;
                send_message(sockfd, &msg);
                receive_response(sockfd, &resp);
                printf("\n[+] Signed out. See you soon!\n");
                return;

            case 12: // Exit
                msg.type = MSG_LOGOUT;
                send_message(sockfd, &msg);
                receive_response(sockfd, &resp);
                printf("\n Thank you for banking with NexaBank!\n");
                return;
                
            default:
                printf("\n[!] Invalid option.\n");
        }

        // Check if session expired (UNAUTHORIZED response)
        if (resp.status == RESP_UNAUTHORIZED && 
            strstr(resp.message, "Invalid session")) {
            printf("\n");
            print_separator();
            printf("SESSION TIMEOUT\n");
            print_separator();
            printf("Session expired. Please sign in again.\n");
            printf("Please login again to continue.\n");
            print_separator();
            printf("\n[Enter] to exit...");
            getchar();
            return;
        }
        
        printf("\n[Enter] to continue...");
        getchar();
    }
}
