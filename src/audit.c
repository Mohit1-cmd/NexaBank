#include "audit.h"
#include "db.h"
#include <time.h>
#include <stdio.h>
#include <string.h>

void audit_log(int user_id, const char *action, const char *details) {
    char query[1024];

    // Build SQL INSERT query for audit_logs
    snprintf(query, sizeof(query), 
             "INSERT INTO audit_logs (user_id, action, details) "
             "VALUES (%d, '%s', '%s')", 
             user_id, action, details);
             
    if (mysql_query(conn, query)) {
        db_check_error(conn, "Audit log insertion");
    }
}
