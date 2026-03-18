#include "server.h"
#include "config.h"
#include "auth.h"         
#include "db.h"
#include "records.h"      
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>        
#include <string.h>      

void create_default_admin() {
    // Check if users table is empty
    const char *query = "SELECT COUNT(*) FROM users";
    if (mysql_query(conn, query)) {
        db_check_error(conn, "Admin check");
        return;
    }
    
    MYSQL_RES *res = mysql_store_result(conn);
    if (!res) return;
    
    MYSQL_ROW row = mysql_fetch_row(res);
    if (row && atoi(row[0]) == 0) {
        printf("Creating default administrator account...\n");
        
        User admin = {0};
        strcpy(admin.username, "admin");
        strcpy(admin.password, "admin123");
        strcpy(admin.name, "System Administrator");
        admin.role = ROLE_ADMIN;
        admin.is_active = 1;
        
        create_user(&admin);
        
        printf("Default admin created - Username: admin, Password: admin123\n");
    }
    mysql_free_result(res);
}

int main(int argc, char *argv[]) {
    int port = SERVER_PORT;
    
    if (argc > 1) {
        port = atoi(argv[1]);
        if (port <= 0 || port > 65535) {
            fprintf(stderr, "Invalid port number\n");
            return 1;
        }
    }
    
    printf("NexaBank - Secure Banking Server\n");
    printf("=================================\n\n");
    
    // Initialize Database
    if (db_init() < 0) {
        fprintf(stderr, "Failed to initialize and connect to database\n");
        return 1;
    }
    
    // Create default admin if not exists
    create_default_admin();
    
    // Clean up any orphaned sessions from previous runs
    #include "sessions.h"
    cleanup_all_sessions();
    
    // Start server
    if (start_server(port) < 0) {
        fprintf(stderr, "Failed to start server\n");
        db_close();
        return 1;
    }
    
    db_close(); // Though ideally unreachable until graceful termination
    return 0;
}

