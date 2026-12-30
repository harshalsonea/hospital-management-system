#include "database.h"
#include <stdio.h>
#include <string.h>

/* Display Room Records */

static void showRoomRecords(const char *query)
{
    MYSQL_RES *result = fetchRecords(query);

    if (result == NULL)
    {
        printf("Unable to fetch records.\n");
        return;
    }

    displayRecords(result);
}

/* 1. View All Rooms */

void viewRooms(void)
{
    printf("\n===== ALL ROOMS =====\n");

    showRoomRecords("SELECT * FROM rooms");
}

/* 2. Add New Room */

void addRoom(void)
{
    char roomNumber[21];
    int departmentId;
    int roomTypeId;
    int floor;
    int maximumBeds;

    printf("\n===== ADD NEW ROOM =====\n");

    printf("Enter Room Number: ");

    if (scanf("%20s", roomNumber) != 1)
        return;

    printf("\n===== DEPARTMENTS =====\n");

    showRoomRecords("SELECT * FROM departments");

    printf("Enter Department ID: ");

    if (scanf("%d", &departmentId) != 1 ||
        departmentId <= 0)
        return;

    printf("\n===== ROOM TYPES =====\n");

    showRoomRecords("SELECT * FROM room_types");

    printf("Enter Room Type ID: ");

    if (scanf("%d", &roomTypeId) != 1 ||
        roomTypeId <= 0)
        return;

    printf("Enter Floor Number: ");

    if (scanf("%d", &floor) != 1)
        return;

    printf("Enter Maximum Beds: ");

    if (scanf("%d", &maximumBeds) != 1 ||
        maximumBeds <= 0)
        return;

    MYSQL_STMT *stmt = mysql_stmt_init(conn);

    if (stmt == NULL)
    {
        printf("Statement initialization failed.\n");
        return;
    }

    const char *query =
        "INSERT INTO rooms "
        "(room_number, department_id, room_type_id, "
        "floor_no, maximum_beds) "
        "VALUES (?, ?, ?, ?, ?)";

    if (mysql_stmt_prepare(stmt, query,
                           strlen(query)) != 0)
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return;
    }

    MYSQL_BIND bind[5] = {0};

    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = roomNumber;
    bind[0].buffer_length = strlen(roomNumber);

    bind[1].buffer_type = MYSQL_TYPE_LONG;
    bind[1].buffer = &departmentId;

    bind[2].buffer_type = MYSQL_TYPE_LONG;
    bind[2].buffer = &roomTypeId;

    bind[3].buffer_type = MYSQL_TYPE_LONG;
    bind[3].buffer = &floor;

    bind[4].buffer_type = MYSQL_TYPE_LONG;
    bind[4].buffer = &maximumBeds;

    if (mysql_stmt_bind_param(stmt, bind) == 0 &&
        mysql_stmt_execute(stmt) == 0)
    {
        printf("Room Added Successfully!\n");
    }
    else
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
    }

    mysql_stmt_close(stmt);
}

/* 3. Search Room */

void searchRoom(void)
{
    int roomId;
    char query[256];

    printf("Enter Room ID: ");

    if (scanf("%d", &roomId) != 1 || roomId <= 0)
    {
        printf("Invalid Room ID.\n");
        return;
    }

    snprintf(query, sizeof(query),
             "SELECT * FROM rooms WHERE room_id = %d",
             roomId);

    showRoomRecords(query);
}

/* 4. View Room Types */

void viewRoomTypes(void)
{
    printf("\n===== ROOM TYPES =====\n");

    showRoomRecords("SELECT * FROM room_types");
}

/* 5. View Room Maintenance */

void viewRoomMaintenance(void)
{
    printf("\n===== ROOM MAINTENANCE =====\n");

    showRoomRecords("SELECT * FROM room_maintenance");
}

/* 6. Update Room Status */

void updateRoomStatus(void)
{
    int roomId;
    int status;
    char query[300];

    const char *statuses[] = {
        "Available",
        "Occupied",
        "Maintenance",
        "Closed"
    };

    printf("\n===== UPDATE ROOM STATUS =====\n");

    printf("Enter Room ID: ");

    if (scanf("%d", &roomId) != 1 || roomId <= 0)
        return;

    printf("1. Available\n");
    printf("2. Occupied\n");
    printf("3. Maintenance\n");
    printf("4. Closed\n");

    printf("Select Status: ");

    if (scanf("%d", &status) != 1 ||
        status < 1 || status > 4)
    {
        printf("Invalid Status.\n");
        return;
    }

    snprintf(query, sizeof(query),
             "UPDATE rooms SET room_status = '%s' "
             "WHERE room_id = %d",
             statuses[status - 1], roomId);

    if (mysql_query(conn, query) == 0)
    {
        if (mysql_affected_rows(conn) > 0)
        {
            printf("Room Status Updated Successfully!\n");
        }
        else
        {
            printf("Room not found or status unchanged.\n");
        }
    }
    else
    {
        printf("Error: %s\n", mysql_error(conn));
    }
}

/* 7. View Available Rooms */

void viewAvailableRooms(void)
{
    printf("\n===== AVAILABLE ROOMS =====\n");

    showRoomRecords(
        "SELECT * FROM rooms "
        "WHERE room_status = 'Available'"
    );
}

/* Room Management Menu */

void roomMenu(void)
{
    int choice;
    int ch;

    while (1)
    {
        printf("\n================================\n");
        printf("       ROOM MANAGEMENT\n");
        printf("================================\n");

        printf("1. View All Rooms\n");
        printf("2. Add New Room\n");
        printf("3. Search Room\n");
        printf("4. View Room Types\n");
        printf("5. View Room Maintenance\n");
        printf("6. Update Room Status\n");
        printf("7. View Available Rooms\n");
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
                viewRooms();
                break;

            case 2:
                addRoom();
                break;

            case 3:
                searchRoom();
                break;

            case 4:
                viewRoomTypes();
                break;

            case 5:
                viewRoomMaintenance();
                break;

            case 6:
                updateRoomStatus();
                break;

            case 7:
                viewAvailableRooms();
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