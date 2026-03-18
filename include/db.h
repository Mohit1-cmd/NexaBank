#ifndef DB_H
#define DB_H

#include <mysql.h>

extern MYSQL *conn;

// Initialize the database connection and create tables if they don't exist
int db_init();

// Close the database connection
void db_close();

// Helper to check for errors during query execution
void db_check_error(MYSQL *conn, const char *msg);

#endif
