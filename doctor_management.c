#include "database.h"
#include <stdio.h>
#include <string.h>

/* Display SQL Records */

static void showDoctorRecords(const char *query)
{
    MYSQL_RES *result = fetchRecords(query);

    if (result == NULL)
    {
        printf("Unable to fetch records.\n");
        return;
    }

    displayRecords(result);
}

/* 1. View All Doctors */

void viewDoctors(void)
{
    printf("\n===== ALL DOCTORS =====\n");

    showDoctorRecords(
        "SELECT * FROM doctors"
    );
}

/* 2. View Available Doctors */

void viewAvailableDoctors(void)
{
    printf("\n===== AVAILABLE DOCTORS =====\n");

    showDoctorRecords(
        "SELECT * FROM available_doctors"
    );
}

/* 3. Search Doctor */

void searchDoctor(int doctorId)
{
    char query[256];

    if (doctorId <= 0)
    {
        printf("Invalid Doctor ID.\n");
        return;
    }

    snprintf(query, sizeof(query),
        "SELECT * FROM doctors "
        "WHERE doctor_id = %d", doctorId);

    showDoctorRecords(query);
}

/* 4. View Doctor Schedule */

void viewDoctorSchedule(void)
{
    printf("\n===== DOCTOR SCHEDULE =====\n");

    showDoctorRecords(
        "SELECT * FROM doctor_schedule"
    );
}

/* 5. View Doctor Leave */

void viewDoctorLeave(void)
{
    printf("\n===== DOCTOR LEAVE =====\n");

    showDoctorRecords(
        "SELECT * FROM doctor_leave"
    );
}

/* 6. Add New Doctor */

void addDoctor(void)
{
    char name[151];
    char specialization[101];
    int departmentId;

    printf("\n===== ADD NEW DOCTOR =====\n");

    printf("Enter Doctor Name: ");

    if (scanf(" %150[^\n]", name) != 1)
        return;

    printf("Enter Specialization: ");

    if (scanf(" %100[^\n]", specialization) != 1)
        return;

    printf("\n===== AVAILABLE DEPARTMENTS =====\n");

    showDoctorRecords(
        "SELECT department_id, department_name "
        "FROM departments"
    );

    printf("Enter Department ID: ");

    if (scanf("%d", &departmentId) != 1 ||
        departmentId <= 0)
    {
        printf("Invalid Department ID.\n");
        return;
    }

    MYSQL_STMT *stmt = mysql_stmt_init(conn);

    if (stmt == NULL)
    {
        printf("Statement initialization failed.\n");
        return;
    }

    const char *query =
        "INSERT INTO doctors "
        "(doctor_name, specialization, department_id) "
        "VALUES (?, ?, ?)";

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
    bind[0].buffer = name;
    bind[0].buffer_length = strlen(name);

    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer = specialization;
    bind[1].buffer_length = strlen(specialization);

    bind[2].buffer_type = MYSQL_TYPE_LONG;
    bind[2].buffer = &departmentId;

    if (mysql_stmt_bind_param(stmt, bind) == 0 &&
        mysql_stmt_execute(stmt) == 0)
    {
        printf("Doctor Added Successfully!\n");
    }
    else
    {
        printf("Error: %s\n",
               mysql_stmt_error(stmt));
    }

    mysql_stmt_close(stmt);
}

/* 7. Update Doctor Availability */

void updateDoctorAvailability(void)
{
    int doctorId, status;
    char query[300];

    const char *availability[] = {
        "Available",
        "Busy",
        "On Leave",
        "Off Duty"
    };

    printf("\n===== UPDATE AVAILABILITY =====\n");

    printf("Enter Doctor ID: ");

    if (scanf("%d", &doctorId) != 1 ||
        doctorId <= 0)
    {
        printf("Invalid Doctor ID.\n");
        return;
    }

    printf("1. Available\n");
    printf("2. Busy\n");
    printf("3. On Leave\n");
    printf("4. Off Duty\n");

    printf("Select Status: ");

    if (scanf("%d", &status) != 1 ||
        status < 1 || status > 4)
    {
        printf("Invalid Status.\n");
        return;
    }

    snprintf(query, sizeof(query),
        "UPDATE doctors SET availability='%s' "
        "WHERE doctor_id=%d",
        availability[status - 1], doctorId);

    if (mysql_query(conn, query) == 0)
    {
        if (mysql_affected_rows(conn) > 0)
        {
            printf("Availability Updated Successfully!\n");
        }
        else
        {
            printf("Doctor not found or status unchanged.\n");
        }
    }
    else
    {
        printf("Error: %s\n", mysql_error(conn));
    }
}

/* Complete Doctor Management Menu */

void doctorMenu(void)
{
    int choice, doctorId, ch;

    while (1)
    {
        printf("\n================================\n");
        printf("       DOCTOR MANAGEMENT\n");
        printf("================================\n");

        printf("1. View All Doctors\n");
        printf("2. View Available Doctors\n");
        printf("3. Search Doctor\n");
        printf("4. View Doctor Schedule\n");
        printf("5. View Doctor Leave\n");
        printf("6. Add New Doctor\n");
        printf("7. Update Doctor Availability\n");
        printf("0. Back to Main Menu\n");

        printf("Enter your choice: ");

        if (scanf("%d", &choice) != 1)
        {
            if (feof(stdin))
                return;

            while ((ch = getchar()) != '\n' &&
                   ch != EOF)
            {
            }

            printf("Invalid Input.\n");
            continue;
        }

        switch (choice)
        {
            case 1:
                viewDoctors();
                break;

            case 2:
                viewAvailableDoctors();
                break;

            case 3:
                printf("Enter Doctor ID: ");

                if (scanf("%d", &doctorId) == 1)
                    searchDoctor(doctorId);
                else
                    printf("Invalid Doctor ID.\n");

                break;

            case 4:
                viewDoctorSchedule();
                break;

            case 5:
                viewDoctorLeave();
                break;

            case 6:
                addDoctor();
                break;

            case 7:
                updateDoctorAvailability();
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
    }
}