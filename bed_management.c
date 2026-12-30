/*
 * =====================================================
 * PROJECT  : ADVANCED HOSPITAL MANAGEMENT SYSTEM
 * TEAM     : GROUP 2
 * FILE     : bed_management.c
 * DATABASE : MySQL Server 8.4
 * =====================================================
 *
 * This module manages hospital beds, bed availability,
 * bed status, allocation records and transfer history.
 *
 * =====================================================
 */


/* ================= HEADER FILES ================= */

#include <stdio.h>
#include <string.h>
#include "database.h"


/* ============= COMMON DISPLAY FUNCTION =========== */

/*
 * Executes a SELECT query and displays database records.
 * The result set is released by displayRecords().
 */

static void showBedRecords(const char *query)
{
    MYSQL_RES *result = fetchRecords(query);

    if (result == NULL)
    {
        printf("Unable to fetch records.\n");
        return;
    }

    displayRecords(result);
}


/* ============= 1. VIEW ALL BEDS ================== */

/*
 * Retrieves and displays all hospital bed records
 * from the beds table.
 */

void viewBeds(void)
{
    printf("\n===== ALL BEDS =====\n");

    showBedRecords("SELECT * FROM beds");
}


/* ============= 2. ADD NEW BED ==================== */

/*
 * Registers a new bed in an existing hospital room.
 * Uses a prepared statement for safe data insertion.
 */

void addBed(void)
{
    int roomId;
    char bedNumber[31];

    printf("\n===== ADD NEW BED =====\n");

    // Display existing hospital rooms.
    showBedRecords("SELECT * FROM rooms");

    // Accept and validate the room ID.
    printf("Enter Room ID: ");

    if (scanf("%d", &roomId) != 1 || roomId <= 0)
    {
        printf("Invalid Room ID.\n");
        return;
    }

    // Accept the bed number.
    printf("Enter Bed Number: ");

    if (scanf("%30s", bedNumber) != 1)
        return;


    /* Initialize MySQL prepared statement */

    MYSQL_STMT *stmt = mysql_stmt_init(conn);

    if (stmt == NULL)
    {
        printf("Statement initialization failed.\n");
        return;
    }

    // New beds receive Available status by default.
    const char *query =
        "INSERT INTO beds (room_id, bed_number) "
        "VALUES (?, ?)";


    /* Prepare SQL query */

    if (mysql_stmt_prepare(stmt, query,
                           strlen(query)) != 0)
    {
        printf("Error: %s\n",
               mysql_stmt_error(stmt));

        mysql_stmt_close(stmt);
        return;
    }


    /* Bind input parameters */

    MYSQL_BIND bind[2] = {0};

    // Parameter 1: Room ID.
    bind[0].buffer_type = MYSQL_TYPE_LONG;
    bind[0].buffer = &roomId;

    // Parameter 2: Bed Number.
    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer = bedNumber;
    bind[1].buffer_length = strlen(bedNumber);


    /* Execute INSERT statement */

    if (mysql_stmt_bind_param(stmt, bind) == 0 &&
        mysql_stmt_execute(stmt) == 0)
    {
        printf("Bed Added Successfully!\n");
    }
    else
    {
        printf("Error: %s\n",
               mysql_stmt_error(stmt));
    }

    // Release prepared statement resources.
    mysql_stmt_close(stmt);
}


/* ============= 3. SEARCH BED ===================== */

/*
 * Searches for a particular bed using its unique ID
 * and displays the matching database record.
 */

void searchBed(void)
{
    int bedId;
    char query[256];

    printf("\n===== SEARCH BED =====\n");

    printf("Enter Bed ID: ");

    if (scanf("%d", &bedId) != 1 || bedId <= 0)
    {
        printf("Invalid Bed ID.\n");
        return;
    }

    // Generate SQL query using the entered bed ID.
    snprintf(query, sizeof(query),
             "SELECT * FROM beds WHERE bed_id = %d",
             bedId);

    showBedRecords(query);
}


/* ============= 4. VIEW AVAILABLE BEDS ============ */

/*
 * Displays beds currently marked as Available
 * in the hospital database.
 */

void viewAvailableBeds(void)
{
    printf("\n===== AVAILABLE BEDS =====\n");

    showBedRecords(
        "SELECT * FROM beds "
        "WHERE bed_status = 'Available'"
    );
}


/* ============= 5. VIEW OCCUPIED BEDS ============= */

/*
 * Displays beds whose current recorded status
 * is Occupied.
 */

void viewOccupiedBeds(void)
{
    printf("\n===== OCCUPIED BEDS =====\n");

    showBedRecords(
        "SELECT * FROM beds "
        "WHERE bed_status = 'Occupied'"
    );
}


/* ============= 6. UPDATE BED STATUS ============== */

/*
 * Updates the administrative status of a bed.
 * Occupied and Reserved beds cannot be modified
 * directly through this operation.
 */

void updateBedStatus(void)
{
    int bedId;
    int status;
    char query[512];

    // Permitted administrative bed statuses.
    const char *statuses[] = {
        "Available",
        "Maintenance",
        "Cleaning"
    };

    printf("\n===== UPDATE BED STATUS =====\n");

    printf("Enter Bed ID: ");

    if (scanf("%d", &bedId) != 1 || bedId <= 0)
    {
        printf("Invalid Bed ID.\n");
        return;
    }


    /* Display available status options */

    printf("1. Available\n");
    printf("2. Maintenance\n");
    printf("3. Cleaning\n");

    printf("Select Status: ");

    if (scanf("%d", &status) != 1 ||
        status < 1 || status > 3)
    {
        printf("Invalid Status.\n");
        return;
    }


    /* Generate SQL UPDATE query */

    // Protect occupied and reserved beds from modification.
    snprintf(query, sizeof(query),
             "UPDATE beds SET bed_status = '%s' "
             "WHERE bed_id = %d "
             "AND bed_status IN "
             "('Available','Maintenance','Cleaning')",
             statuses[status - 1], bedId);


    /* Execute database update */

    if (mysql_query(conn, query) == 0)
    {
        if (mysql_affected_rows(conn) > 0)
        {
            printf("Bed Status Updated Successfully!\n");
        }
        else
        {
            printf("Bed not found, protected or unchanged.\n");
        }
    }
    else
    {
        printf("Error: %s\n", mysql_error(conn));
    }
}


/* ============= 7. BED ALLOCATION RECORDS ========= */

/*
 * Displays existing bed allocation records
 * stored in the bed_allocations table.
 */

void viewBedAllocations(void)
{
    printf("\n===== BED ALLOCATION RECORDS =====\n");

    showBedRecords("SELECT * FROM bed_allocations");
}


/* ============= 8. BED TRANSFER HISTORY =========== */

/*
 * Displays historical bed transfer records
 * without modifying the database.
 */

void viewBedTransfers(void)
{
    printf("\n===== BED TRANSFER HISTORY =====\n");

    showBedRecords("SELECT * FROM bed_transfers");
}


/* ============= BED MANAGEMENT MENU =============== */

/*
 * Controls all Bed Management operations.
 * Called from the main hospital management menu.
 */

void bedMenu(void)
{
    int choice;
    int ch;

    // Continue until the user selects option zero.
    while (1)
    {
        printf("\n================================\n");
        printf("        BED MANAGEMENT\n");
        printf("================================\n");

        printf("1. View All Beds\n");
        printf("2. Add New Bed\n");
        printf("3. Search Bed\n");
        printf("4. View Available Beds\n");
        printf("5. View Occupied Beds\n");
        printf("6. Update Bed Status\n");
        printf("7. View Bed Allocations\n");
        printf("8. View Bed Transfer History\n");
        printf("0. Back to Main Menu\n");

        printf("--------------------------------\n");
        printf("Enter your choice: ");


        /* Validate user input */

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


        /* Execute selected operation */

        switch (choice)
        {
            case 1:
                viewBeds();
                break;

            case 2:
                addBed();
                break;

            case 3:
                searchBed();
                break;

            case 4:
                viewAvailableBeds();
                break;

            case 5:
                viewOccupiedBeds();
                break;

            case 6:
                updateBedStatus();
                break;

            case 7:
                viewBedAllocations();
                break;

            case 8:
                viewBedTransfers();
                break;

            case 0:
                return;

            default:
                printf("Invalid Choice.\n");
        }

        // Clear remaining input characters.
        while ((ch = getchar()) != '\n' &&
               ch != EOF)
        {
        }
    }
}


/* ================= END OF FILE =================== */