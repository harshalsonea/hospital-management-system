
#ifndef DATABASE_H
#define DATABASE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mysql.h>

/* Database configuration */

#define DB_HOST "localhost"
#define DB_NAME "hospital_operations_advanced"
#define DB_PORT 3306

/* Common database connection */

extern MYSQL *conn;

/* Connection functions */

int connectDatabase(
    const char *username,
    const char *password
);

void closeDatabase(void);

int isDatabaseConnected(void);

/* Query functions */

int executeQuery(const char *query);

MYSQL_RES *fetchRecords(const char *query);

void displayRecords(MYSQL_RES *result);

/* Transaction functions */

int beginTransaction(void);

int commitTransaction(void);

int rollbackTransaction(void);

/* Utility functions */

void showDatabaseError(void);

unsigned long long getLastInsertID(void);

unsigned long long getAffectedRows(void);

#endif
