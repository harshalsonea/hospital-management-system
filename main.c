/*
 * =====================================================
 * PROJECT  : ADVANCED HOSPITAL MANAGEMENT SYSTEM
 * TEAM     : GROUP 2
 * FILE     : main.c
 * LANGUAGE : C Programming
 * DATABASE : MySQL Server 8.4
 * =====================================================
 *
 * This file acts as the central controller of the
 * Hospital Management System.
 *
 * It manages database connectivity, input validation
 * and navigation between different hospital modules.
 *
 * AVAILABLE MODULES:
 *
 * 1. Doctor Management
 * 2. Department Management
 * 3. Room Management
 * 4. Bed Management
 * 5. Admission Management
 *
 * =====================================================
 */


/* ================= HEADER FILES ================= */

#include <stdio.h>
#include <stdlib.h>
#include "database.h"


/* ============== MODULE DECLARATIONS ============= */

// Doctor Management module.
void doctorMenu(void);

// Department Management module.
void departmentMenu(void);

// Room Management module.
void roomMenu(void);

// Bed Management module.
void bedMenu(void);

// Admission Management module.
void admissionMenu(void);


/* ================= MAIN FUNCTION ================= */

int main(void)
{
    int choice;
    int ch;


    /* ============ DATABASE CREDENTIALS ============ */

    // Retrieve database credentials from environment.
    const char *username = getenv("HOSPITAL_DB_USER");
    const char *password = getenv("HOSPITAL_DB_PASSWORD");


    /* ============ CREDENTIAL VALIDATION =========== */

    if (username == NULL || password == NULL)
    {
        printf("Database credentials are missing.\n");

        return 1;
    }


    /* ============ DATABASE CONNECTION ============= */

    // Establish a connection with the MySQL database.
    if (!connectDatabase(username, password))
    {
        printf("Database Connection Failed!\n");

        return 1;
    }


    /* ============ CONNECTION SUCCESS ============== */

    printf("\n====================================\n");
    printf(" DATABASE CONNECTED SUCCESSFULLY\n");
    printf("====================================\n");


    /* ============ HOSPITAL MAIN MENU ============== */

    // Continue displaying the menu until user exits.
    while (1)
    {
        printf("\n====================================\n");
        printf("     HOSPITAL MANAGEMENT SYSTEM\n");
        printf("              GROUP 2\n");
        printf("====================================\n");

        printf("1. Doctor Management\n");
        printf("2. Department Management\n");
        printf("3. Room Management\n");
        printf("4. Bed Management\n");
        printf("5. Admission Management\n");
        printf("0. Exit\n");

        printf("------------------------------------\n");
        printf("Enter your choice: ");


        /* ============ INPUT VALIDATION ============ */

        if (scanf("%d", &choice) != 1)
        {
            if (feof(stdin))
                break;

            // Remove invalid characters.
            while ((ch = getchar()) != '\n' &&
                   ch != EOF)
            {
            }

            printf("Invalid Input. Try Again.\n");

            continue;
        }


        /* ============ MENU CONTROLLER ============= */

        /*
         * Each hospital module has its own menu.
         * Control returns here after module completion.
         */

        switch (choice)
        {
            /* -------- Doctor Management -------- */

            case 1:

                // Manage doctors and availability.
                doctorMenu();

                break;


            /* ------ Department Management ------ */

            case 2:

                // Manage hospital departments.
                departmentMenu();

                break;


            /* -------- Room Management ---------- */

            case 3:

                // Manage hospital rooms.
                roomMenu();

                break;


            /* -------- Bed Management ----------- */

            case 4:

                // Manage beds and allocation records.
                bedMenu();

                break;


            /* -------- Admission Management ----- */

            case 5:

                // Manage patients and admissions.
                admissionMenu();

                break;


            /* -------- Exit Application --------- */

            case 0:

                printf("\nExiting Hospital Management System...\n");

                // Close the active database connection.
                closeDatabase();

                printf("Database Connection Closed.\n");

                return 0;


            /* -------- Invalid Selection -------- */

            default:

                printf("Invalid Choice. Try Again.\n");
        }
    }


    /* ============ RESOURCE CLEANUP ================ */

    closeDatabase();


    /* ============ PROGRAM TERMINATION ============= */

    return 0;
}


/* ================= END OF FILE =================== */