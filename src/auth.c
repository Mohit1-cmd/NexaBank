#include "auth.h"
#include "db.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

int authenticate_user(const char *username, const char *password, User *user) {
    char query[512];
    snprintf(query, sizeof(query), 
             "SELECT user_id, username, password, name, role, is_active "
             "FROM users WHERE username='%s' AND password='%s' AND is_active=1", 
             username, password);

    if (mysql_query(conn, query)) {
        db_check_error(conn, "Authenticate user");
        return -1;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (res == NULL) return -1;

    MYSQL_ROW row = mysql_fetch_row(res);
    if (row) {
        user->user_id = atoi(row[0]);
        strncpy(user->username, row[1], MAX_USERNAME - 1);
        strncpy(user->password, row[2], MAX_PASSWORD - 1);
        strncpy(user->name, row[3], MAX_NAME - 1);
        user->role = atoi(row[4]);
        user->is_active = atoi(row[5]);
        mysql_free_result(res);
        return 0; // Found
    }

    mysql_free_result(res);
    return -1; // Not found
}

int create_user(User *user) {
    // Check if username exists
    char check_query[256];
    snprintf(check_query, sizeof(check_query), 
             "SELECT user_id FROM users WHERE username='%s'", user->username);
             
    if (mysql_query(conn, check_query)) return -1;
    MYSQL_RES *res = mysql_store_result(conn);
    if (res && mysql_num_rows(res) > 0) {
        mysql_free_result(res);
        return -2; // Username exists
    }
    if (res) mysql_free_result(res);

    char insert_query[1024];
    snprintf(insert_query, sizeof(insert_query),
             "INSERT INTO users (username, password, name, role, is_active) "
             "VALUES ('%s', '%s', '%s', %d, 1)",
             user->username, user->password, user->name, user->role);

    if (mysql_query(conn, insert_query)) {
        db_check_error(conn, "Create user");
        return -1;
    }
    
    user->user_id = mysql_insert_id(conn);
    user->is_active = 1;
    return 0;
}

int update_user(User *user) {
    char query[1024];
    snprintf(query, sizeof(query),
             "UPDATE users SET name='%s', role=%d, is_active=%d "
             "WHERE user_id=%d",
             user->name, user->role, user->is_active, user->user_id);

    if (mysql_query(conn, query)) {
        db_check_error(conn, "Update user");
        return -1;
    }
    
    return mysql_affected_rows(conn) > 0 ? 0 : -1;
}

int change_password(int user_id, const char *old_pass, const char *new_pass) {
    char query[512];
    snprintf(query, sizeof(query),
             "UPDATE users SET password='%s' WHERE user_id=%d AND password='%s'",
             new_pass, user_id, old_pass);

    if (mysql_query(conn, query)) {
        db_check_error(conn, "Change password");
        return -1;
    }
    
    return mysql_affected_rows(conn) > 0 ? 0 : -1;
}

int get_user_by_id(int user_id, User *user) {
    char query[256];
    snprintf(query, sizeof(query), 
             "SELECT user_id, username, password, name, role, is_active "
             "FROM users WHERE user_id=%d", user_id);

    if (mysql_query(conn, query)) return -1;

    MYSQL_RES *res = mysql_store_result(conn);
    if (res == NULL) return -1;

    MYSQL_ROW row = mysql_fetch_row(res);
    if (row) {
        user->user_id = atoi(row[0]);
        strncpy(user->username, row[1], MAX_USERNAME - 1);
        strncpy(user->password, row[2], MAX_PASSWORD - 1);
        strncpy(user->name, row[3], MAX_NAME - 1);
        user->role = atoi(row[4]);
        user->is_active = atoi(row[5]);
        mysql_free_result(res);
        return 0;
    }

    mysql_free_result(res);
    return -1;
}
