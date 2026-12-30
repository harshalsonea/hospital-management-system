
#include "database.h"

/* Global database connection */

MYSQL *conn = NULL;


/* =========================================
   CONNECT TO MYSQL DATABASE
   ========================================= */

int connectDatabase(
    const char *username,
    const char *password
)
{
    if (conn != NULL)
    {
        return 1;
    }

    conn = mysql_init(NULL);

    if (conn == NULL)
    {
        printf("MySQL initialization failed.\n");
        return 0;
    }

    unsigned int timeout = 10;

    mysql_options(
        conn,
        MYSQL_OPT_CONNECT_TIMEOUT,
        &timeout
    );

    if (mysql_real_connect(
            conn,
            DB_HOST,
            username,
            password,
            DB_NAME,
            DB_PORT,
            NULL,
            0
        ) == NULL)
    {
        showDatabaseError();

        mysql_close(conn);
        conn = NULL;

        return 0;
    }

    if (mysql_set_character_set(
            conn,
            "utf8mb4"
        ) != 0)
    {
        showDatabaseError();
        closeDatabase();
        return 0;
    }

    printf("\n");
    printf("====================================\n");
    printf(" DATABASE CONNECTED SUCCESSFULLY\n");
    printf("====================================\n");

    printf("Database : %s\n", DB_NAME);
    printf("Host     : %s\n", DB_HOST);
    printf("Port     : %d\n", DB_PORT);

    return 1;
}


/* =========================================
   CLOSE DATABASE CONNECTION
   ========================================= */

void closeDatabase(void)
{
    if (conn != NULL)
    {
        mysql_close(conn);

        conn = NULL;

        printf("\nDatabase connection closed.\n");
    }
}


/* =========================================
   CHECK DATABASE CONNECTION
   ========================================= */

int isDatabaseConnected(void)
{
    if (conn == NULL)
    {
        return 0;
    }

    return mysql_ping(conn) == 0;
}


/* =========================================
   DISPLAY DATABASE ERROR
   ========================================= */

void showDatabaseError(void)
{
    if (conn != NULL)
    {
        printf("\nDatabase Error: %s\n",
               mysql_error(conn));

        printf("Error Code: %u\n",
               mysql_errno(conn));
    }
    else
    {
        printf("Database is not connected.\n");
    }
}


/* =========================================
   EXECUTE INSERT, UPDATE, DELETE
   ========================================= */

int executeQuery(const char *query)
{
    if (conn == NULL || query == NULL)
    {
        printf("Invalid database operation.\n");
        return 0;
    }

    if (mysql_query(conn, query) != 0)
    {
        showDatabaseError();
        return 0;
    }

    if (mysql_field_count(conn) != 0)
    {
        MYSQL_RES *result =
            mysql_store_result(conn);

        if (result != NULL)
        {
            mysql_free_result(result);
        }

        printf("Use fetchRecords for SELECT queries.\n");
        return 0;
    }

    return 1;
}


/* =========================================
   FETCH SELECT QUERY RECORDS
   ========================================= */

MYSQL_RES *fetchRecords(const char *query)
{
    MYSQL_RES *result;

    if (conn == NULL || query == NULL)
    {
        printf("Invalid database operation.\n");
        return NULL;
    }

    if (mysql_query(conn, query) != 0)
    {
        showDatabaseError();
        return NULL;
    }

    result = mysql_store_result(conn);

    if (result == NULL)
    {
        if (mysql_field_count(conn) != 0)
        {
            showDatabaseError();
        }
        else
        {
            printf("Query returned no result set.\n");
        }

        return NULL;
    }

    return result;
}


/* =========================================
   DISPLAY DATABASE RECORDS
   ========================================= */

void displayRecords(MYSQL_RES *result)
{
    MYSQL_ROW row;
    MYSQL_FIELD *fields;

    unsigned int columns;
    unsigned int i;

    if (result == NULL)
    {
        return;
    }

    columns = mysql_num_fields(result);

    fields = mysql_fetch_fields(result);

    printf("\n");

    for (i = 0; i < columns; i++)
    {
        printf("%s\t", fields[i].name);
    }

    printf("\n");

    for (i = 0; i < columns; i++)
    {
        printf("----------------");
    }

    printf("\n");

    while ((row = mysql_fetch_row(result)))
    {
        for (i = 0; i < columns; i++)
        {
            printf("%s\t",
                   row[i] ? row[i] : "NULL");
        }

        printf("\n");
    }

    printf("\nTotal Records: %llu\n",
           (unsigned long long)
           mysql_num_rows(result));

    mysql_free_result(result);
}


/* =========================================
   START DATABASE TRANSACTION
   ========================================= */

int beginTransaction(void)
{
    return executeQuery("START TRANSACTION");
}


/* =========================================
   COMMIT DATABASE TRANSACTION
   ========================================= */

int commitTransaction(void)
{
    if (conn == NULL)
    {
        return 0;
    }

    if (mysql_commit(conn) != 0)
    {
        showDatabaseError();
        return 0;
    }

    return 1;
}


/* =========================================
   ROLLBACK DATABASE TRANSACTION
   ========================================= */

int rollbackTransaction(void)
{
    if (conn == NULL)
    {
        return 0;
    }

    if (mysql_rollback(conn) != 0)
    {
        showDatabaseError();
        return 0;
    }

    return 1;
}


/* =========================================
   GET LAST INSERTED RECORD ID
   ========================================= */

unsigned long long getLastInsertID(void)
{
    if (conn == NULL)
    {
        return 0;
    }

    return (unsigned long long)
           mysql_insert_id(conn);
}


/* =========================================
   GET NUMBER OF AFFECTED RECORDS
   ========================================= */

unsigned long long getAffectedRows(void)
{
    if (conn == NULL)
    {
        return 0;
    }

    return (unsigned long long)
           mysql_affected_rows(conn);
}
