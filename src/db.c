#include "db.h"
#include <stdio.h>
#include <stdlib.h>

MYSQL *conn = NULL;

void db_check_error(MYSQL *conn, const char *msg) {
    if (mysql_errno(conn)) {
        fprintf(stderr, "DB Error [%s]: %s\n", msg, mysql_error(conn));
    }
}

int db_init() {
    conn = mysql_init(NULL);
    if (conn == NULL) {
        fprintf(stderr, "mysql_init() failed\n");
        return -1;
    }

    // Connect to the database "banking_system"
    if (mysql_real_connect(conn, "localhost", "root", "americacaptain1", 
          "banking_system", 0, NULL, 0) == NULL) {
        db_check_error(conn, "mysql_real_connect");
        mysql_close(conn);
        return -1;
    }

    printf("Connected to MySQL database successfully.\n");

    // Enable auto-commit (default, but good to ensure)
    mysql_autocommit(conn, 1);

    // Create Tables
    const char *create_users_table = 
        "CREATE TABLE IF NOT EXISTS users ("
        "user_id INT PRIMARY KEY AUTO_INCREMENT, "
        "username VARCHAR(50) UNIQUE NOT NULL, "
        "password VARCHAR(128) NOT NULL, "
        "name VARCHAR(100) NOT NULL, "
        "role INT NOT NULL, "
        "is_active INT NOT NULL DEFAULT 1"
        ");";

    const char *create_accounts_table = 
        "CREATE TABLE IF NOT EXISTS accounts ("
        "account_id INT PRIMARY KEY AUTO_INCREMENT, "
        "user_id INT NOT NULL, "
        "balance DOUBLE NOT NULL DEFAULT 0.0, "
        "is_active INT NOT NULL DEFAULT 1, "
        "FOREIGN KEY (user_id) REFERENCES users(user_id) ON DELETE CASCADE"
        ");";

    const char *create_transactions_table = 
        "CREATE TABLE IF NOT EXISTS transactions ("
        "transaction_id INT PRIMARY KEY AUTO_INCREMENT, "
        "sender_id INT, "
        "receiver_id INT, "
        "amount DOUBLE NOT NULL, "
        "type INT NOT NULL, "
        "timestamp BIGINT NOT NULL, "
        "status INT NOT NULL"
        ");";

    const char *create_loans_table = 
        "CREATE TABLE IF NOT EXISTS loans ("
        "loan_id INT PRIMARY KEY AUTO_INCREMENT, "
        "user_id INT NOT NULL, "
        "amount DOUBLE NOT NULL, "
        "status INT NOT NULL, "
        "assigned_employee_id INT "
        ");";

    const char *create_sessions_table = 
        "CREATE TABLE IF NOT EXISTS sessions ("
        "session_id INT PRIMARY KEY AUTO_INCREMENT, "
        "user_id INT NOT NULL, "
        "login_time BIGINT NOT NULL, "
        "is_active INT NOT NULL DEFAULT 1, "
        "ip_address VARCHAR(50) NOT NULL"
        ");";

    if (mysql_query(conn, create_users_table)) db_check_error(conn, "Create users table");
    if (mysql_query(conn, create_accounts_table)) db_check_error(conn, "Create accounts table");
    if (mysql_query(conn, create_transactions_table)) db_check_error(conn, "Create transactions table");
    if (mysql_query(conn, create_loans_table)) db_check_error(conn, "Create loans table");
    if (mysql_query(conn, create_sessions_table)) db_check_error(conn, "Create sessions table");

    const char *create_audit_logs_table = 
        "CREATE TABLE IF NOT EXISTS audit_logs ("
        "id INT PRIMARY KEY AUTO_INCREMENT, "
        "user_id INT NOT NULL, "
        "action VARCHAR(255) NOT NULL, "
        "details TEXT,"
        "timestamp TIMESTAMP DEFAULT CURRENT_TIMESTAMP"
        ");";
    if (mysql_query(conn, create_audit_logs_table)) db_check_error(conn, "Create audit_logs table");

    return 0;
}

void db_close() {
    if (conn != NULL) {
        mysql_close(conn);
        conn = NULL;
    }
}
