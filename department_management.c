#include "database.h"
#include <stdio.h>
#include <string.h>

/* Display SQL records */

static void showDepartmentRecords(const char *query)
{
    MYSQL_RES *result = fetchRecords(query);

    if (result == NULL)
    {
        printf("Unable to fetch records.\n");
        return;
    }

    displayRecords(result);
}

/* 1. View All Departments */

void viewDepartments(void)
{
    printf("\n===== ALL DEPARTMENTS =====\n");

    showDepartmentRecords(
        "SELECT * FROM departments"
    );
}

/* 2. Add New Department */

void addDepartment(void)
{
    char name[101];
    char opening[20];
    char closing[20];
    int floor;

    printf("\n===== ADD DEPARTMENT =====\n");

    printf("Department Name: ");
    if (scanf(" %100[^\n]", name) != 1)
        return;

    printf("Floor Number: ");
    if (scanf("%d", &floor) != 1)
        return;

    printf("Opening Time (HH:MM:SS): ");
    if (scanf("%19s", opening) != 1)
        return;

    printf("Closing Time (HH:MM:SS): ");
    if (scanf("%19s", closing) != 1)
        return;

    MYSQL_STMT *stmt = mysql_stmt_init(conn);

    if (stmt == NULL)
        return;

    const char *query =
        "INSERT INTO departments "
        "(department_name, floor_no, "
        "opening_time, closing_time) "
        "VALUES (?, ?, ?, ?)";

    if (mysql_stmt_prepare(stmt, query,
                           strlen(query)) != 0)
    {
        printf("Error: %s\n",
               mysql_stmt_error(stmt));

        mysql_stmt_close(stmt);
        return;
    }

    MYSQL_BIND bind[4] = {0};

    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = name;
    bind[0].buffer_length = strlen(name);

    bind[1].buffer_type = MYSQL_TYPE_LONG;
    bind[1].buffer = &floor;

    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer = opening;
    bind[2].buffer_length = strlen(opening);

    bind[3].buffer_type = MYSQL_TYPE_STRING;
    bind[3].buffer = closing;
    bind[3].buffer_length = strlen(closing);

    if (mysql_stmt_bind_param(stmt, bind) == 0 &&
        mysql_stmt_execute(stmt) == 0)
    {
        printf("Department Added Successfully!\n");
    }
    else
    {
        printf("Error: %s\n",
               mysql_stmt_error(stmt));
    }

    mysql_stmt_close(stmt);
}

/* 3. Search Department */

void searchDepartment(void)
{
    int id;
    char query[256];

    printf("Enter Department ID: ");

    if (scanf("%d", &id) != 1 || id <= 0)
        return;

    snprintf(query, sizeof(query),
        "SELECT * FROM departments "
        "WHERE department_id = %d", id);

    showDepartmentRecords(query);
}

/* 4. View Department Doctors */

void viewDepartmentDoctors(void)
{
    int id;
    char query[256];

    printf("Enter Department ID: ");

    if (scanf("%d", &id) != 1 || id <= 0)
        return;

    snprintf(query, sizeof(query),
        "SELECT * FROM doctors "
        "WHERE department_id = %d", id);

    showDepartmentRecords(query);
}

/* 5. View Available Doctors */

void viewDepartmentAvailableDoctors(void)
{
    int id;
    char query[300];

    printf("Enter Department ID: ");

    if (scanf("%d", &id) != 1 || id <= 0)
        return;

    snprintf(query, sizeof(query),
        "SELECT * FROM doctors "
        "WHERE department_id = %d "
        "AND availability = 'Available'", id);

    showDepartmentRecords(query);
}

/* 6. Department Bed Report */

void viewDepartmentBedReport(void)
{
    printf("\n===== DEPARTMENT BED REPORT =====\n");

    showDepartmentRecords(
        "SELECT * FROM department_bed_report"
    );
}

/* 7. Update Department Timings */

void updateDepartmentTimings(void)
{
    int id;
    char opening[20];
    char closing[20];

    printf("Enter Department ID: ");

    if (scanf("%d", &id) != 1 || id <= 0)
        return;

    printf("New Opening Time (HH:MM:SS): ");

    if (scanf("%19s", opening) != 1)
        return;

    printf("New Closing Time (HH:MM:SS): ");

    if (scanf("%19s", closing) != 1)
        return;

    MYSQL_STMT *stmt = mysql_stmt_init(conn);

    if (stmt == NULL)
        return;

    const char *query =
        "UPDATE departments "
        "SET opening_time = ?, closing_time = ? "
        "WHERE department_id = ?";

    if (mysql_stmt_prepare(stmt, query,
                           strlen(query)) != 0)
    {
        printf("Error: %s\n",
               mysql_stmt_error(stmt));

        mysql_stmt_close(stmt);
        return;
    }

    MYSQL_BIND bind[3] = {0};

    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = opening;
    bind[0].buffer_length = strlen(opening);

    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer = closing;
    bind[1].buffer_length = strlen(closing);

    bind[2].buffer_type = MYSQL_TYPE_LONG;
    bind[2].buffer = &id;

    if (mysql_stmt_bind_param(stmt, bind) == 0 &&
        mysql_stmt_execute(stmt) == 0)
    {
        if (mysql_stmt_affected_rows(stmt) > 0)
            printf("Timings Updated Successfully!\n");
        else
            printf("Department not found or unchanged.\n");
    }
    else
    {
        printf("Error: %s\n",
               mysql_stmt_error(stmt));
    }

    mysql_stmt_close(stmt);
}

/* Department Management Menu */

void departmentMenu(void)
{
    int choice;
    int ch;

    do
    {
        printf("\n================================\n");
        printf("     DEPARTMENT MANAGEMENT\n");
        printf("================================\n");

        printf("1. View All Departments\n");
        printf("2. Add New Department\n");
        printf("3. Search Department\n");
        printf("4. View Department Doctors\n");
        printf("5. View Available Doctors\n");
        printf("6. Department Bed Report\n");
        printf("7. Update Department Timings\n");
        printf("0. Back to Doctor Menu\n");

        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1)
        {
            if (feof(stdin))
                return;

            while ((ch = getchar()) != '\n' &&
                   ch != EOF)
            {
            }

            printf("Invalid input.\n");
            continue;
        }

        switch (choice)
        {
            case 1:
                viewDepartments();
                break;

            case 2:
                addDepartment();
                break;

            case 3:
                searchDepartment();
                break;

            case 4:
                viewDepartmentDoctors();
                break;

            case 5:
                viewDepartmentAvailableDoctors();
                break;

            case 6:
                viewDepartmentBedReport();
                break;

            case 7:
                updateDepartmentTimings();
                break;

            case 0:
                return;

            default:
                printf("Invalid Choice.\n");
        }

        while ((ch = getchar()) != '\n' &&
               ch != EOF)
        {
        }

    } while (1);
}