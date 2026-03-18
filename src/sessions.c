#include "sessions.h"
#include "db.h"
#include <string.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>

int create_session(int user_id, const char *ip_address, Session *session) {
    // Check if user already has an active session
    char check_query[256];
    snprintf(check_query, sizeof(check_query), 
             "SELECT session_id FROM sessions WHERE user_id=%d AND is_active=1", user_id);
             
    if (mysql_query(conn, check_query)) return -1;
    MYSQL_RES *res = mysql_store_result(conn);
    if (res && mysql_num_rows(res) > 0) {
        mysql_free_result(res);
        return -2; // User already logged in
    }
    if (res) mysql_free_result(res);

    char insert_query[512];
    snprintf(insert_query, sizeof(insert_query),
             "INSERT INTO sessions (user_id, login_time, is_active, ip_address) "
             "VALUES (%d, %ld, 1, '%s')", user_id, (long)time(NULL), ip_address);

    if (mysql_query(conn, insert_query)) {
        db_check_error(conn, "Create session");
        return -1;
    }
    
    session->session_id = mysql_insert_id(conn);
    session->user_id = user_id;
    session->login_time = time(NULL);
    session->is_active = 1;
    strncpy(session->ip_address, ip_address, sizeof(session->ip_address) - 1);
    
    return 0;
}

int validate_session(int session_id, int user_id) {
    char query[256];
    snprintf(query, sizeof(query), 
             "SELECT login_time FROM sessions "
             "WHERE session_id=%d AND user_id=%d AND is_active=1", 
             session_id, user_id);

    if (mysql_query(conn, query)) return 0;

    MYSQL_RES *res = mysql_store_result(conn);
    if (res == NULL) return 0;

    MYSQL_ROW row = mysql_fetch_row(res);
    int valid = 0;
    
    if (row) {
        time_t login_time = atol(row[0]);
        time_t current_time = time(NULL);
        time_t session_age = current_time - login_time;
        
        if (session_age > SESSION_TIMEOUT) {
            // Session expired
            char deactivate_query[256];
            snprintf(deactivate_query, sizeof(deactivate_query), 
                     "UPDATE sessions SET is_active=0 WHERE session_id=%d", session_id);
            mysql_query(conn, deactivate_query);
                     
            printf("[Session] Session %d expired after %ld seconds\n", 
                   session_id, session_age);
        } else {
            // Session still valid, update last activity time
            char update_query[256];
            snprintf(update_query, sizeof(update_query), 
                     "UPDATE sessions SET login_time=%ld WHERE session_id=%d", 
                     (long)current_time, session_id);
            mysql_query(conn, update_query);
            valid = 1;
        }
    }
    
    mysql_free_result(res);
    return valid;
}

int update_session_activity(int session_id) {
    char query[256];
    snprintf(query, sizeof(query),
             "UPDATE sessions SET login_time=%ld WHERE session_id=%d AND is_active=1",
             (long)time(NULL), session_id);

    if (mysql_query(conn, query)) return -1;
    return mysql_affected_rows(conn) > 0 ? 0 : -1;
}

int destroy_session(int session_id) {
    char query[256];
    snprintf(query, sizeof(query),
             "UPDATE sessions SET is_active=0 WHERE session_id=%d",
             session_id);

    if (mysql_query(conn, query)) return -1;
    return 0;
}

void cleanup_all_sessions() {
    const char *query = "UPDATE sessions SET is_active=0 WHERE is_active=1";
    if (mysql_query(conn, query) == 0) {
        printf("Cleaned up orphaned sessions\n");
    }
}
