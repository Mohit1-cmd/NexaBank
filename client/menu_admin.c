#include "menu_admin.h"
#include "protocol.h"
#include "util.h"
#include <stdio.h>
#include <string.h>

void admin_menu(int sockfd, int user_id, int session_id) {
    int choice;
    Message msg;
    Response resp;
    
    while (1) {
        print_separator();
        printf("         ►  ADMIN CONTROL PANEL  ◄\n");
        print_separator();
        printf("1. Onboard New Staff Member\n");
        printf("2. View Staff Directory\n");
        printf("3. Edit Customer Profile\n");
        printf("4. Edit Staff Profile\n");
        printf("5. Reassign User Role\n");
        printf("6. Update Password\n");
        printf("7. Sign Out\n");
        printf("8. Quit\n");
        print_separator();
        printf("Select an option: ");
        scanf("%d", &choice);
        clear_input_buffer();
        
        memset(&msg, 0, sizeof(Message));
        memset(&resp, 0, sizeof(Response));
        
        msg.user_id = user_id;
        msg.session_id = session_id;
        
        switch (choice) {
            case 1: // Onboard New Staff Member
                {
                    char username[MAX_USERNAME], password[MAX_PASSWORD], name[MAX_NAME];
                    char role_choice[20];
                    int role_type;
                    
                    printf("\n[ Onboard New Staff ]\n");
                    printf("Username        : ");
                    fgets(username, sizeof(username), stdin);
                    username[strcspn(username, "\n")] = 0;
                    
                    // Validate username length
                    if (strlen(username) < 3) {
                        printf("\n[!] Username must be at least 3 characters.\n");
                        break;
                    }
                    
                    printf("Password        : ");
                    fgets(password, sizeof(password), stdin);
                    password[strcspn(password, "\n")] = 0;
                    
                    // Validate password length
                    if (strlen(password) < 6) {
                        printf("\n[!] Password must be at least 6 characters.\n");
                        break;
                    }
                    
                    printf("Full Name       : ");
                    fgets(name, sizeof(name), stdin);
                    name[strcspn(name, "\n")] = 0;
                    
                    // Validate name
                    if (strlen(name) < 2) {
                        printf("\n[!] Name must be at least 2 characters.\n");
                        break;
                    }
                    
                    printf("\nAssign Role:\n");
                    printf("1. Staff Employee  (handles customers & loans)\n");
                    printf("2. Branch Manager  (full account management)\n");
                    printf("Choice (1-2)    : ");
                    scanf("%d", &role_type);
                    clear_input_buffer();
                    
                    if (role_type == 2) {
                        strcpy(role_choice, "MANAGER");
                    } else {
                        strcpy(role_choice, "EMPLOYEE");
                    }
                    
                    // Pack data: username:password:name:role
                    snprintf(msg.data, sizeof(msg.data), "%s:%s:%s:%s", 
                            username, password, name, role_choice);
                    
                    msg.type = MSG_ADD_EMPLOYEE;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        printf("\n[+] %s\n", resp.message);
                        printf("\nNew Staff Details:\n");
                        printf("  Username     : %s\n", username);
                        printf("  Full Name    : %s\n", name);
                        printf("  Role         : %s\n", role_choice);
                        printf("  Temp Password: %s\n", password);
                        printf("\n[i] Share these credentials securely via a trusted channel.\n");
                    } else {
                        printf("\n[X] Failed: %s\n", resp.message);
                    }
                }
                break;

            case 2: // View All Employees - NEW
                {
                    msg.type = MSG_LIST_EMPLOYEES;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        if (resp.count == 0) {
                            printf("\n[ Staff Directory ]\n");
                            printf("No staff members found.\n");
                            printf("\n[i] Use option 1 to onboard your first staff member.\n");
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
                                    printf("%-8d %-20s %-30s %-12s %-10s\n", 
                                           uid, uname, fname, role, status);
                                    
                                    if (strcmp(role, "Manager") == 0) {
                                        mgr_count++;
                                    } else {
                                        emp_count++;
                                    }
                                }
                                line = strtok(NULL, "\n");
                            }
                            
                            printf("--------------------------------------------------------------------------------\n");
                            printf("Total: %d employee(s), %d manager(s)\n", emp_count, mgr_count);
                        }
                    } else {
                        printf("\n[X] Failed: %s\n", resp.message);
                    }
                }
                break;


            case 3: // Modify Customer Details
                {
                    int customer_id, field_choice;
                    char new_value[256];
                    char view_list;
                    
                    printf("\n[ Edit Customer Profile ]\n");
                    printf("Show customer list first? (y/n): ");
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
                            printf("Could not fetch customer list.\n\n");
                        }
                    }
                    
                    printf("Enter Customer ID to edit: ");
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
                            printf("\n[!] Value too short (min 2 characters).\n");
                            break;
                        }
                        
                        if (field_choice == 2 && strlen(new_value) < 3) {
                            printf("\n[!] Username must be at least 3 characters.\n");
                            break;
                        }
                        
                        if (field_choice == 3 && strlen(new_value) < 6) {
                            printf("\n[!] Password must be at least 6 characters.\n");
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
                        printf("\n[+] %s\n", resp.message);
                        
                        const char *fields[] = {"", "Full Name", "Username", "Password", 
                                            "Account Status (Activated)", "Account Status (Deactivated)"};
                        printf("  Field Modified: %s\n", fields[field_choice]);
                        if (field_choice <= 3) {
                            printf("  New Value: %s\n", new_value);
                        }
                    } else {
                        printf("\n[X] %s\n", resp.message);
                    }
                }
                break;


                
            case 4: // Modify Employee Details
                {
                    int employee_id, field_choice;
                    char new_value[256];
                    char view_list;
                    
                    printf("\n[ Edit Staff Profile ]\n");
                    printf("Show staff list first? (y/n): ");
                    scanf("%c", &view_list);
                    clear_input_buffer();
                    
                    // View employee list if requested
                    if (view_list == 'y' || view_list == 'Y') {
                        Message list_msg = {0};
                        Response list_resp = {0};
                        
                        list_msg.user_id = user_id;
                        list_msg.session_id = session_id;
                        list_msg.type = MSG_LIST_EMPLOYEES;
                        
                        send_message(sockfd, &list_msg);
                        receive_response(sockfd, &list_resp);
                        
                        if (list_resp.status == RESP_SUCCESS) {
                            printf("\n[ Staff Directory ]\n");
                            printf("%-8s %-20s %-30s %-12s %-10s\n", 
                                "User ID", "Username", "Full Name", "Role", "Status");
                            printf("--------------------------------------------------------------------------------\n");
                            
                            // Parse and display employee data
                            char *line = strtok(list_resp.data, "\n");
                            while (line != NULL) {
                                int uid;
                                char uname[MAX_USERNAME], fname[MAX_NAME], role[20], status[20];
                                sscanf(line, "%d|%[^|]|%[^|]|%[^|]|%s", &uid, uname, fname, role, status);
                                printf("%-8d %-20s %-30s %-12s %-10s\n", uid, uname, fname, role, status);
                                line = strtok(NULL, "\n");
                            }
                            printf("--------------------------------------------------------------------------------\n");
                            printf("Total employees: %d\n\n", list_resp.count);
                        } else {
                            printf("Could not load staff list.\n\n");
                        }
                    }
                    
                    printf("Enter Staff ID to edit: ");
                    scanf("%d", &employee_id);
                    clear_input_buffer();
                    
                    if (employee_id <= 0) {
                        printf("\n[!] Invalid staff ID.\n");
                        break;
                    }
                    
                    printf("\nSelect field to modify:\n");
                    printf("1. Full Name\n");
                    printf("2. Username\n");
                    printf("3. Password\n");
                    printf("4. Change Role to Employee\n");
                    printf("5. Change Role to Manager\n");
                    printf("6. Activate Account\n");
                    printf("7. Deactivate Account\n");
                    printf("Enter choice (1-7): ");
                    scanf("%d", &field_choice);
                    clear_input_buffer();
                    
                    if (field_choice < 1 || field_choice > 7) {
                        printf("\n[!] Invalid selection.\n");
                        break;
                    }
                    
                    
                    if (field_choice >= 4 && field_choice <= 7) {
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
                    
                    // Pack data: employee_id:field_choice:new_value
                    snprintf(msg.data, sizeof(msg.data), "%d:%d:%s", 
                            employee_id, field_choice, new_value);
                    
                    msg.type = MSG_MODIFY_EMPLOYEE;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        printf("\n %s\n", resp.message);
                        
                        const char *fields[] = {"", "Full Name", "Username", "Password", 
                                            "Role (Changed to Employee)", "Role (Changed to Manager)",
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

                
            case 5: // Manage User Roles
                {
                    int target_user_id, new_role;
                    char view_list;
                    
                    printf("\n[ Manage User Roles ]\n");
                    printf("Show user directory? (y/n): ");
                    scanf("%c", &view_list);
                    clear_input_buffer();
                    
                    // View user list if requested
                    if (view_list == 'y' || view_list == 'Y') {
                        Message list_msg = {0};
                        Response list_resp = {0};
                        
                        list_msg.user_id = user_id;
                        list_msg.session_id = session_id;
                        list_msg.type = MSG_LIST_ALL_USERS;
                        
                        send_message(sockfd, &list_msg);
                        receive_response(sockfd, &list_resp);
                        
                        if (list_resp.status == RESP_SUCCESS) {
                            printf("\n--- All Users ---\n");
                            printf("%-8s %-20s %-30s %-12s %-10s\n", 
                                "User ID", "Username", "Full Name", "Current Role", "Status");
                            printf("--------------------------------------------------------------------------------\n");
                            
                            // Parse and display user data
                            char *line = strtok(list_resp.data, "\n");
                            while (line != NULL) {
                                int uid;
                                char uname[MAX_USERNAME], fname[MAX_NAME], role[20], status[20];
                                sscanf(line, "%d|%[^|]|%[^|]|%[^|]|%s", &uid, uname, fname, role, status);
                                printf("%-8d %-20s %-30s %-12s %-10s\n", uid, uname, fname, role, status);
                                line = strtok(NULL, "\n");
                            }
                            printf("--------------------------------------------------------------------------------\n");
                            printf("Total users: %d\n\n", list_resp.count);
                        } else {
                            printf("Could not fetch user list.\n\n");
                        }
                    }
                    
                    printf("Enter User ID to reassign: ");
                    scanf("%d", &target_user_id);
                    clear_input_buffer();
                    
                    if (target_user_id <= 0) {
                        printf("\n[!] Invalid user ID.\n");
                        break;
                    }
                    
                    printf("\nSelect new role:\n");
                    printf("1. Customer\n");
                    printf("2. Employee\n");
                    printf("3. Manager\n");
                    printf("4. Administrator\n");
                    printf("Enter choice (1-4): ");
                    scanf("%d", &new_role);
                    clear_input_buffer();
                    
                    if (new_role < 1 || new_role > 4) {
                        printf("\n[!] Invalid role selection.\n");
                        break;
                    }
                    
                    // Confirm role change (especially for admin role)
                    if (new_role == 4) {
                        char confirm;
                        printf("\n  [!!] CAUTION: Granting Administrator access!\n");
                        printf("This gives unrestricted system-wide access.\n");
                        printf("Proceed? (y/n): ");
                        scanf("%c", &confirm);
                        clear_input_buffer();
                        
                        if (confirm != 'y' && confirm != 'Y') {
                            printf("\n[i] Role reassignment cancelled.\n");
                            break;
                        }
                    }
                    
                    // Pack data: target_user_id:new_role
                    snprintf(msg.data, sizeof(msg.data), "%d:%d", target_user_id, new_role);
                    
                    msg.type = MSG_MANAGE_ROLES;
                    send_message(sockfd, &msg);
                    receive_response(sockfd, &resp);
                    
                    if (resp.status == RESP_SUCCESS) {
                        printf("\n %s\n", resp.message);
                        
                        // Parse response data
                        int uid;
                        char uname[MAX_USERNAME], old_role[20], new_role_str[20];
                        if (sscanf(resp.data, "%d|%[^|]|%[^|]|%s", 
                                &uid, uname, old_role, new_role_str) == 4) {
                            printf("\n[ Role Change Summary ]\n");
                            printf("  User ID: %d\n", uid);
                            printf("  Username: %s\n", uname);
                            printf("  Old Role: %s\n", old_role);
                            printf("  New Role: %s\n", new_role_str);
                            printf("\n[i] The user must re-login for the new role to apply.\n");
                        }
                    } else {
                        printf("\n[X] %s\n", resp.message);
                    }
                }
                break;

                
            case 6: // Change Password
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
                printf("\n Thank you for using NexaBank. Goodbye!\n");
                return;
                
            default:
                printf("\n[!] Invalid option. Try again.\n");
        }
        
        printf("\n[Enter] to continue...");
        getchar();
    }
}
