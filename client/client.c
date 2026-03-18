#include "net.h"
#include "protocol.h"
#include "util.h"
#include "menu_customer.h"
#include "menu_employee.h"
#include "menu_manager.h"
#include "menu_admin.h"
#include "../include/records.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SERVER_HOST "127.0.0.1"

int main(int argc, char *argv[]) {
    int sockfd;
    char host[50] = SERVER_HOST;
    int port = SERVER_PORT; // Default port
    
    if (argc > 1) {
        strncpy(host, argv[1], sizeof(host) - 1);
    }
    if (argc > 2) {
        port = atoi(argv[2]);
    }
    
    printf("╔════════════════════════════════════════╗\n");
    printf("║     NexaBank  -  Secure Banking Portal ║\n");
    printf("╚════════════════════════════════════════╝\n\n");
    
    // Connect to server
    sockfd = connect_to_server(host, port);
    if (sockfd < 0) {
        fprintf(stderr, "[!] Unable to reach the server at %s:%d\n", host, port);
        fprintf(stderr, "    Make sure the server is running and try again.\n");
        return 1;
    }
    
    printf("[OK] Connected to %s:%d\n\n", host, port);
    
    // Login
    char username[MAX_USERNAME], password[MAX_PASSWORD];
    printf("[ Sign In ]\n");
    print_separator();
    printf("Username : ");
    fgets(username, sizeof(username), stdin);
    username[strcspn(username, "\n")] = 0;
    
    printf("Password : ");
    fgets(password, sizeof(password), stdin);
    password[strcspn(password, "\n")] = 0;
    
    Message login_msg = {0};
    Response login_resp = {0};
    
    login_msg.type = MSG_LOGIN;
    strncpy(login_msg.username, username, MAX_USERNAME - 1);
    strncpy(login_msg.password, password, MAX_PASSWORD - 1);
    
    send_message(sockfd, &login_msg);
    receive_response(sockfd, &login_resp);

    if (login_resp.status != RESP_SUCCESS) {
        printf("\n[X] Sign-in failed: %s\n", login_resp.message);
        disconnect_from_server(sockfd);
        return 1;
    }

    // Parse login response
    int user_id, session_id, role;
    sscanf(login_resp.data, "%d:%d:%d", &user_id, &session_id, &role);

    printf("\n >> %s\n", login_resp.message);
    printf("Hello, %s! Welcome back to NexaBank.\n", username);

    // Display session timeout info
    printf("\n");
    print_separator();
    printf("  Auto-logout: 30 minutes of inactivity\n");
    printf("  Keep your credentials safe. Never share your password.\n");
    print_separator();
    printf("\n");


    // Route to appropriate menu based on role
    switch (role) {
        case ROLE_CUSTOMER:
            customer_menu(sockfd, user_id, session_id);
            break;
        case ROLE_EMPLOYEE:
            employee_menu(sockfd, user_id, session_id);
            break;
        case ROLE_MANAGER:
            manager_menu(sockfd, user_id, session_id);
            break;
        case ROLE_ADMIN:
            admin_menu(sockfd, user_id, session_id);
            break;
        default:
            printf("Unknown role assigned to this account.\n");
    }
    
    disconnect_from_server(sockfd);
    return 0;
}
