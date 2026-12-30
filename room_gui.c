/*
 * ============================================================================
 * PROJECT     : ADVANCED HOSPITAL MANAGEMENT SYSTEM
 * TEAM        : GROUP 2
 * MODULE      : ROOM MANAGEMENT GUI
 * LANGUAGE    : C (Win32 API)
 * DATABASE    : MySQL 8.4
 * ============================================================================
 * DESCRIPTION :
 *     Provides a native Windows graphical user interface (GUI) for managing
 *     hospital room records using fictional data. Uses the existing
 *     database.h and database.c connection layer.
 *
 * KEY FEATURES :
 *     - Add new room (uses hex-encoded SQL literal for room number)
 *     - View all rooms and available rooms
 *     - Search room by ID
 *     - Update room status (Available / Occupied / Maintenance / Closed)
 *       with protection against modifying rooms containing occupied/reserved beds
 *     - View room types and room maintenance logs
 *     - Generate room statistics (room count and planned bed capacity)
 *
 * CONFIGURATION :
 *     Database credentials are supplied via environment variables:
 *         - HOSPITAL_DB_USER
 *         - HOSPITAL_DB_PASSWORD
 *
 * DISCLAIMER :
 *     This application is strictly an educational demonstration project and
 *     is NOT intended for real-world clinical or production hospital use.
 * ============================================================================
 */

/* ============================================================================
 * HEADER INCLUDES
 * ============================================================================ */

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "database.h"

/* ============================================================================
 * APPLICATION CONSTANTS & CONFIGURATION
 * ============================================================================ */

/* Window class names and titles */
#define DASHBOARD_WINDOW_CLASS    "RoomDashboard"
#define FORM_WINDOW_CLASS         "RoomEntryForm"
#define DASHBOARD_WINDOW_TITLE    "Hospital Management - Room Management"
#define APP_DIALOG_TITLE          "Room Management"

/* Main dashboard window dimensions */
#define DASHBOARD_WIN_WIDTH       1050
#define DASHBOARD_WIN_HEIGHT      690

/* Child form window dimensions and position */
#define FORM_WIN_X                150
#define FORM_WIN_Y                150
#define FORM_WIN_WIDTH            490
#define FORM_WIN_HEIGHT           340

/* Dashboard control layout dimensions */
#define DASHBOARD_MARGIN_X        20
#define DASHBOARD_HEADER_WIDTH    990
#define DASHBOARD_BUTTON_WIDTH    340
#define DASHBOARD_BUTTON_HEIGHT   48
#define DASHBOARD_BUTTON_START_Y  100
#define DASHBOARD_BUTTON_STEP_Y   60
#define DASHBOARD_BUTTON_COUNT    8

#define OUTPUT_PANEL_X            380
#define OUTPUT_PANEL_Y            100
#define OUTPUT_PANEL_WIDTH        630
#define OUTPUT_PANEL_HEIGHT       468
#define OUTPUT_TEXT_MAX_LIMIT     1000000

#define FOOTER_LABEL_X            20
#define FOOTER_LABEL_Y            610
#define FOOTER_LABEL_WIDTH        500
#define FOOTER_LABEL_HEIGHT       25

#define EXIT_BUTTON_X             860
#define EXIT_BUTTON_Y             590
#define EXIT_BUTTON_WIDTH         150
#define EXIT_BUTTON_HEIGHT        40

/* Form control layout dimensions */
#define FORM_LABEL_X              20
#define FORM_LABEL_WIDTH          140
#define FORM_LABEL_HEIGHT         25
#define FORM_INPUT_X              165
#define FORM_INPUT_WIDTH          280
#define FORM_EDIT_HEIGHT          28
#define FORM_COMBO_HEIGHT         150
#define FORM_BUTTON_Y             240
#define FORM_BUTTON_WIDTH         125
#define FORM_BUTTON_HEIGHT        35
#define FORM_SAVE_BUTTON_X        165
#define FORM_CANCEL_BUTTON_X      310

/* Buffer sizes and input limits */
#define ID_BUFFER_SIZE            64
#define ROOM_NUM_BUFFER_SIZE      21
#define ESCAPED_HEX_BUFFER_SIZE   43
#define FLOOR_BUFFER_SIZE         16
#define SMALL_SQL_BUFFER_SIZE     256
#define LARGE_SQL_BUFFER_SIZE     1024

#define MAX_ID_TEXT_LENGTH        10
#define MAX_ROOM_NUM_LENGTH       20
#define MAX_FLOOR_TEXT_LENGTH     10
#define MAX_FLOOR_NUMBER          200

#define MAX_FORM_FIELDS           5
#define ROOM_STATUS_COUNT         4

/* Environment variable names */
#define ENV_DB_USER               "HOSPITAL_DB_USER"
#define ENV_DB_PASSWORD           "HOSPITAL_DB_PASSWORD"

/* ============================================================================
 * CONTROL IDENTIFIERS & OPERATION MODES
 * ============================================================================ */

enum ControlIDs {
    ID_CONTROL_NONE           = 0,

    /* Dashboard button IDs */
    ID_BTN_ADD_ROOM           = 1,
    ID_BTN_VIEW_ALL           = 2,
    ID_BTN_SEARCH_ROOM        = 3,
    ID_BTN_VIEW_AVAILABLE     = 4,
    ID_BTN_UPDATE_STATUS      = 5,
    ID_BTN_VIEW_TYPES         = 6,
    ID_BTN_VIEW_MAINTENANCE   = 7,
    ID_BTN_GENERATE_STATS     = 8,
    ID_BTN_EXIT               = 9,

    /* Child form button IDs */
    ID_FORM_SUBMIT            = 201,
    ID_FORM_CANCEL            = 202
};

enum FormModes {
    MODE_ADD_ROOM             = 1,
    MODE_SEARCH_ROOM          = 3,
    MODE_UPDATE_STATUS        = 5
};

/* ============================================================================
 * GLOBAL MODULE STATE
 * ============================================================================ */

/* Window handles for the dashboard, output panel, and active child form */
static HWND dashboard = NULL;
static HWND output = NULL;
static HWND form = NULL;
static HWND fields[MAX_FORM_FIELDS] = { NULL, NULL, NULL, NULL, NULL };

/* Shared font handle applied to all native Win32 controls */
static HFONT font = NULL;

/* Identifies which database operation the currently open form performs */
static int mode = 0;

/* Predefined room status values matching the database ENUM definition */
static const char *roomStatuses[ROOM_STATUS_COUNT] = {
    "Available",
    "Occupied",
    "Maintenance",
    "Closed"
};

/* ============================================================================
 * FUNCTION PROTOTYPES
 * ============================================================================ */

/* UI Helper Functions */
static HWND control(
    HWND parent,
    const char *className,
    const char *text,
    DWORD style,
    int x,
    int y,
    int width,
    int height,
    int id
);
static HWND editField(HWND parent, const char *label, int y, int limit);
static void errorBox(HWND owner, const char *message);
static void append(const char *text);
static void openForm(int operation);

/* Input Validation Helpers */
static int readId(HWND field, int *id);

/* Database Utility Helpers */
static void showRecords(const char *title, const char *sql);

/* Core Room Operations */
static int saveRoom(HWND owner);
static int updateRoom(HWND owner, int id);

/* Window Procedures */
static LRESULT CALLBACK formProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
static LRESULT CALLBACK mainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

/* ============================================================================
 * UI HELPER FUNCTIONS
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : control
 * Purpose  : Create a native Win32 child control with a consistent font.
 * ----------------------------------------------------------------------------
 */
static HWND control(
    HWND parent,
    const char *className,
    const char *text,
    DWORD style,
    int x,
    int y,
    int width,
    int height,
    int id
) {
    HWND child = CreateWindowA(
        className,
        text,
        WS_CHILD | WS_VISIBLE | style,
        x,
        y,
        width,
        height,
        parent,
        (HMENU)(INT_PTR)id,
        GetModuleHandleA(NULL),
        NULL
    );

    if (child != NULL && font != NULL) {
        SendMessageA(child, WM_SETFONT, (WPARAM)font, TRUE);
    }

    return child;
}

/*
 * ----------------------------------------------------------------------------
 * Function : errorBox
 * Purpose  : Display an application or database error in a message box.
 * ----------------------------------------------------------------------------
 */
static void errorBox(HWND owner, const char *message) {
    MessageBoxA(
        owner,
        message != NULL ? message : "An unknown error occurred.",
        APP_DIALOG_TITLE,
        MB_OK | MB_ICONERROR
    );
}

/*
 * ----------------------------------------------------------------------------
 * Function : append
 * Purpose  : Append text to the end of the read-only output panel.
 * ----------------------------------------------------------------------------
 */
static void append(const char *text) {
    if (output == NULL || text == NULL) {
        return;
    }

    LRESULT length = GetWindowTextLengthA(output);
    SendMessageA(output, EM_SETSEL, (WPARAM)length, (LPARAM)length);
    SendMessageA(output, EM_REPLACESEL, FALSE, (LPARAM)text);
}

/*
 * ----------------------------------------------------------------------------
 * Function : editField
 * Purpose  : Create a labelled single-line text input with a bounded length.
 * ----------------------------------------------------------------------------
 */
static HWND editField(HWND parent, const char *label, int y, int limit) {
    control(
        parent,
        "STATIC",
        label,
        0,
        FORM_LABEL_X,
        y + 4,
        FORM_LABEL_WIDTH,
        FORM_LABEL_HEIGHT,
        ID_CONTROL_NONE
    );

    HWND input = control(
        parent,
        "EDIT",
        "",
        WS_BORDER | ES_AUTOHSCROLL | WS_TABSTOP,
        FORM_INPUT_X,
        y,
        FORM_INPUT_WIDTH,
        FORM_EDIT_HEIGHT,
        ID_CONTROL_NONE
    );

    SendMessageA(input, EM_SETLIMITTEXT, (WPARAM)limit, 0);
    return input;
}

/* ============================================================================
 * INPUT VALIDATION HELPERS
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : readId
 * Purpose  : Parse an input field into a positive integer ID. Rejects empty,
 *            non-numeric, zero, negative, or overflowing values before
 *            constructing numeric SQL queries.
 * ----------------------------------------------------------------------------
 */
static int readId(HWND field, int *id) {
    char text[ID_BUFFER_SIZE];
    char *end = NULL;

    GetWindowTextA(field, text, sizeof(text));
    long value = strtol(text, &end, 10);

    if (end == text || *end != '\0' || value <= 0 || value > INT_MAX) {
        return 0;
    }

    *id = (int)value;
    return 1;
}

/* ============================================================================
 * DATABASE UTILITY HELPERS
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : showRecords
 * Purpose  : Execute a SELECT query and render all returned columns and values
 *            (including SQL NULL values) into the output panel.
 * ----------------------------------------------------------------------------
 */
static void showRecords(const char *title, const char *sql) {
    SetWindowTextA(output, title);
    append("\r\n========================================\r\n");

    if (mysql_query(conn, sql)) {
        append(mysql_error(conn));
        return;
    }

    MYSQL_RES *res = mysql_store_result(conn);
    if (res == NULL) {
        append(mysql_error(conn));
        return;
    }

    unsigned int count = mysql_num_fields(res);
    MYSQL_FIELD *columns = mysql_fetch_fields(res);
    MYSQL_ROW row;

    if (mysql_num_rows(res) == 0) {
        append("No records found.\r\n");
    }

    while ((row = mysql_fetch_row(res)) != NULL) {
        for (unsigned int i = 0; i < count; i++) {
            append(columns[i].name);
            append(": ");
            append(row[i] != NULL ? row[i] : "NULL");
            append("\r\n");
        }
        append("----------------------------------------\r\n");
    }

    mysql_free_result(res);

    /* Scroll back to the top of the output panel */
    SendMessageA(output, EM_SETSEL, 0, 0);
    SendMessageA(output, EM_SCROLLCARET, 0, 0);
}

/* ============================================================================
 * CORE ROOM OPERATIONS
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : saveRoom
 * Purpose  : Validate numeric fields (department ID, room type ID, floor 0-200,
 *            and positive bed capacity), encode the room number as a hex SQL
 *            literal to avoid quoting issues, and insert the room record.
 * ----------------------------------------------------------------------------
 */
static int saveRoom(HWND owner) {
    char number[ROOM_NUM_BUFFER_SIZE];
    char escaped[ESCAPED_HEX_BUFFER_SIZE];
    char sql[LARGE_SQL_BUFFER_SIZE];
    char floorText[FLOOR_BUFFER_SIZE];
    char *end = NULL;

    int departmentId = 0;
    int roomTypeId = 0;
    int maxBeds = 0;

    GetWindowTextA(fields[0], number, sizeof(number));
    GetWindowTextA(fields[3], floorText, sizeof(floorText));

    long floorNo = strtol(floorText, &end, 10);

    if (number[0] == '\0' ||
        !readId(fields[1], &departmentId) ||
        !readId(fields[2], &roomTypeId) ||
        end == floorText ||
        *end != '\0' ||
        floorNo < 0 ||
        floorNo > MAX_FLOOR_NUMBER ||
        !readId(fields[4], &maxBeds)) {
        errorBox(
            owner,
            "Enter a room number, valid IDs, floor (0-200) and positive bed capacity."
        );
        return 0;
    }

    /* Encode room number as a hexadecimal SQL literal to avoid quoting issues */
    mysql_hex_string(escaped, number, (unsigned long)strlen(number));

    snprintf(
        sql,
        sizeof(sql),
        "INSERT INTO rooms ("
        "room_number, department_id, room_type_id, floor_no, maximum_beds"
        ") VALUES (UNHEX('%s'), %d, %d, %ld, %d)",
        escaped,
        departmentId,
        roomTypeId,
        floorNo,
        maxBeds
    );

    if (mysql_query(conn, sql)) {
        errorBox(owner, mysql_error(conn));
        return 0;
    }

    return 1;
}

/*
 * ----------------------------------------------------------------------------
 * Function : updateRoom
 * Purpose  : Update room status using predefined ENUM values while preventing
 *            changes to rooms that contain occupied or reserved beds.
 * ----------------------------------------------------------------------------
 */
static int updateRoom(HWND owner, int id) {
    char sql[LARGE_SQL_BUFFER_SIZE];

    LRESULT choice = SendMessageA(fields[1], CB_GETCURSEL, 0, 0);
    if (choice < 0 || choice >= ROOM_STATUS_COUNT) {
        errorBox(owner, "Select a status.");
        return 0;
    }

    /* Do not close or reopen rooms containing occupied or reserved beds */
    snprintf(
        sql,
        sizeof(sql),
        "UPDATE rooms r SET room_status='%s' "
        "WHERE room_id=%d "
        "AND NOT EXISTS ("
        "SELECT 1 FROM beds b "
        "WHERE b.room_id=r.room_id "
        "AND b.bed_status IN ('Occupied','Reserved'))",
        roomStatuses[choice],
        id
    );

    if (mysql_query(conn, sql)) {
        errorBox(owner, mysql_error(conn));
        return 0;
    }

    if (mysql_affected_rows(conn) == 0) {
        errorBox(
            owner,
            "No change: check room ID, existing status or occupied/reserved beds."
        );
        return 0;
    }

    return 1;
}

/* ============================================================================
 * CHILD FORM WINDOW PROCEDURE & LAUNCHER
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : formProc
 * Purpose  : Handles child form submissions (Save, Search, Cancel) and returns
 *            focus to the dashboard upon closing.
 * ----------------------------------------------------------------------------
 */
static LRESULT CALLBACK formProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_COMMAND: {
            int controlId = LOWORD(wp);

            if (controlId == ID_FORM_SUBMIT) {
                int id = 0;
                char sql[SMALL_SQL_BUFFER_SIZE];

                if (mode == MODE_ADD_ROOM) {
                    if (!saveRoom(hwnd)) {
                        return 0;
                    }
                    showRecords(
                        "ALL ROOMS",
                        "SELECT * FROM rooms ORDER BY room_id"
                    );
                } else {
                    if (!readId(fields[0], &id)) {
                        errorBox(hwnd, "Enter a valid room ID.");
                        return 0;
                    }

                    if (mode == MODE_UPDATE_STATUS && !updateRoom(hwnd, id)) {
                        return 0;
                    }

                    snprintf(
                        sql,
                        sizeof(sql),
                        "SELECT * FROM rooms WHERE room_id=%d",
                        id
                    );
                    showRecords("ROOM DETAILS", sql);
                }

                DestroyWindow(hwnd);
                return 0;
            }

            if (controlId == ID_FORM_CANCEL) {
                DestroyWindow(hwnd);
                return 0;
            }
            break;
        }

        case WM_DESTROY:
            form = NULL;
            EnableWindow(dashboard, TRUE);
            SetForegroundWindow(dashboard);
            return 0;
    }

    return DefWindowProcA(hwnd, msg, wp, lp);
}

/*
 * ----------------------------------------------------------------------------
 * Function : openForm
 * Purpose  : Build and display the modal-like entry form for the selected
 *            room management operation.
 * ----------------------------------------------------------------------------
 */
static void openForm(int operation) {
    const char *title =
        (operation == MODE_ADD_ROOM)
            ? "Add Room"
            : (operation == MODE_UPDATE_STATUS)
                ? "Update Room Status"
                : "Search Room";

    mode = operation;

    form = CreateWindowExA(
        WS_EX_DLGMODALFRAME,
        FORM_WINDOW_CLASS,
        title,
        WS_CAPTION | WS_SYSMENU,
        FORM_WIN_X,
        FORM_WIN_Y,
        FORM_WIN_WIDTH,
        FORM_WIN_HEIGHT,
        dashboard,
        NULL,
        GetModuleHandleA(NULL),
        NULL
    );

    if (form == NULL) {
        errorBox(dashboard, "Unable to open form.");
        return;
    }

    fields[0] = editField(
        form,
        (operation == MODE_ADD_ROOM) ? "Room Number" : "Room ID",
        20,
        (operation == MODE_ADD_ROOM) ? MAX_ROOM_NUM_LENGTH : MAX_ID_TEXT_LENGTH
    );

    if (operation == MODE_ADD_ROOM) {
        fields[1] = editField(form, "Department ID", 60, MAX_ID_TEXT_LENGTH);
        fields[2] = editField(form, "Room Type ID", 100, MAX_ID_TEXT_LENGTH);
        fields[3] = editField(form, "Floor Number", 140, MAX_FLOOR_TEXT_LENGTH);
        fields[4] = editField(form, "Maximum Beds", 180, MAX_ID_TEXT_LENGTH);
    } else if (operation == MODE_UPDATE_STATUS) {
        control(
            form,
            "STATIC",
            "New Status",
            0,
            FORM_LABEL_X,
            64,
            FORM_LABEL_WIDTH,
            FORM_LABEL_HEIGHT,
            ID_CONTROL_NONE
        );

        fields[1] = control(
            form,
            "COMBOBOX",
            "",
            CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
            FORM_INPUT_X,
            60,
            FORM_INPUT_WIDTH,
            FORM_COMBO_HEIGHT,
            ID_CONTROL_NONE
        );

        for (int i = 0; i < ROOM_STATUS_COUNT; i++) {
            SendMessageA(fields[1], CB_ADDSTRING, 0, (LPARAM)roomStatuses[i]);
        }
        SendMessageA(fields[1], CB_SETCURSEL, 0, 0);
    }

    const char *submitText = (operation == MODE_SEARCH_ROOM) ? "Search" : "Save";

    control(
        form,
        "BUTTON",
        submitText,
        BS_DEFPUSHBUTTON | WS_TABSTOP,
        FORM_SAVE_BUTTON_X,
        FORM_BUTTON_Y,
        FORM_BUTTON_WIDTH,
        FORM_BUTTON_HEIGHT,
        ID_FORM_SUBMIT
    );

    control(
        form,
        "BUTTON",
        "Cancel",
        WS_TABSTOP,
        FORM_CANCEL_BUTTON_X,
        FORM_BUTTON_Y,
        FORM_BUTTON_WIDTH,
        FORM_BUTTON_HEIGHT,
        ID_FORM_CANCEL
    );

    EnableWindow(dashboard, FALSE);
    ShowWindow(form, SW_SHOW);
    SetFocus(fields[0]);
}

/* ============================================================================
 * MAIN DASHBOARD WINDOW PROCEDURE
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : mainProc
 * Purpose  : Route the eight dashboard button actions to their corresponding
 *            database queries and entry forms.
 * ----------------------------------------------------------------------------
 */
static LRESULT CALLBACK mainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_COMMAND: {
            switch (LOWORD(wp)) {
                case ID_BTN_ADD_ROOM:
                    openForm(MODE_ADD_ROOM);
                    break;

                case ID_BTN_VIEW_ALL:
                    showRecords(
                        "ALL ROOMS",
                        "SELECT * FROM rooms ORDER BY room_id"
                    );
                    break;

                case ID_BTN_SEARCH_ROOM:
                    openForm(MODE_SEARCH_ROOM);
                    break;

                case ID_BTN_VIEW_AVAILABLE:
                    showRecords(
                        "AVAILABLE ROOMS",
                        "SELECT * FROM rooms "
                        "WHERE room_status='Available' "
                        "ORDER BY room_id"
                    );
                    break;

                case ID_BTN_UPDATE_STATUS:
                    openForm(MODE_UPDATE_STATUS);
                    break;

                case ID_BTN_VIEW_TYPES:
                    showRecords("ROOM TYPES", "SELECT * FROM room_types");
                    break;

                case ID_BTN_VIEW_MAINTENANCE:
                    showRecords(
                        "ROOM MAINTENANCE",
                        "SELECT * FROM room_maintenance"
                    );
                    break;

                case ID_BTN_GENERATE_STATS:
                    showRecords(
                        "ROOM STATISTICS",
                        "SELECT room_status, COUNT(*) AS total_rooms, "
                        "SUM(maximum_beds) AS planned_bed_capacity "
                        "FROM rooms GROUP BY room_status"
                    );
                    break;

                case ID_BTN_EXIT:
                    DestroyWindow(hwnd);
                    break;
            }
            return 0;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcA(hwnd, msg, wp, lp);
}

/* ============================================================================
 * APPLICATION ENTRY POINT
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : WinMain
 * Purpose  : Read database credentials from environment variables, connect to
 *            MySQL, register window classes, build the dashboard UI, and run
 *            the Win32 message loop.
 * ----------------------------------------------------------------------------
 */
int WINAPI WinMain(
    HINSTANCE instance,
    HINSTANCE previous,
    LPSTR command,
    int show
) {
    (void)previous;
    (void)command;

    static const char *buttons[DASHBOARD_BUTTON_COUNT] = {
        "Add New Room",
        "View All Rooms",
        "Search Room",
        "View Available Rooms",
        "Update Room Status",
        "View Room Types",
        "View Room Maintenance",
        "Generate Room Statistics"
    };

    const char *user = getenv(ENV_DB_USER);
    const char *password = getenv(ENV_DB_PASSWORD);

    if (user == NULL || password == NULL) {
        errorBox(NULL, "Set database environment variables first.");
        return 1;
    }

    connectDatabase(user, password);
    if (conn == NULL || mysql_ping(conn)) {
        errorBox(NULL, "MySQL connection failed.");
        closeDatabase();
        return 1;
    }

    font = (HFONT)GetStockObject(DEFAULT_GUI_FONT);

    /* Register dashboard window class */
    WNDCLASSA wc;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = mainProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpszClassName = DASHBOARD_WINDOW_CLASS;

    /* Register child form window class */
    WNDCLASSA fc = wc;
    fc.lpfnWndProc = formProc;
    fc.lpszClassName = FORM_WINDOW_CLASS;

    if (!RegisterClassA(&wc) || !RegisterClassA(&fc)) {
        closeDatabase();
        return 1;
    }

    /* Create main dashboard window */
    dashboard = CreateWindowA(
        wc.lpszClassName,
        DASHBOARD_WINDOW_TITLE,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        DASHBOARD_WIN_WIDTH,
        DASHBOARD_WIN_HEIGHT,
        NULL,
        NULL,
        instance,
        NULL
    );

    if (dashboard == NULL) {
        closeDatabase();
        return 1;
    }

    /* Build dashboard header controls */
    control(
        dashboard,
        "STATIC",
        "HOSPITAL MANAGEMENT SYSTEM | GROUP 2",
        0,
        DASHBOARD_MARGIN_X,
        20,
        DASHBOARD_HEADER_WIDTH,
        28,
        ID_CONTROL_NONE
    );

    control(
        dashboard,
        "STATIC",
        "MySQL Status: CONNECTED | Room Management (Demo)",
        0,
        DASHBOARD_MARGIN_X,
        55,
        DASHBOARD_HEADER_WIDTH,
        25,
        ID_CONTROL_NONE
    );

    /* Build dashboard action buttons */
    for (int i = 0; i < DASHBOARD_BUTTON_COUNT; i++) {
        control(
            dashboard,
            "BUTTON",
            buttons[i],
            WS_TABSTOP,
            DASHBOARD_MARGIN_X,
            DASHBOARD_BUTTON_START_Y + (i * DASHBOARD_BUTTON_STEP_Y),
            DASHBOARD_BUTTON_WIDTH,
            DASHBOARD_BUTTON_HEIGHT,
            ID_BTN_ADD_ROOM + i
        );
    }

    /* Build read-only output panel */
    output = control(
        dashboard,
        "EDIT",
        "",
        WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        OUTPUT_PANEL_X,
        OUTPUT_PANEL_Y,
        OUTPUT_PANEL_WIDTH,
        OUTPUT_PANEL_HEIGHT,
        ID_CONTROL_NONE
    );
    SendMessageA(output, EM_SETLIMITTEXT, OUTPUT_TEXT_MAX_LIMIT, 0);

    /* Build footer label and Exit button */
    control(
        dashboard,
        "STATIC",
        "Educational Demonstration | Group 2",
        0,
        FOOTER_LABEL_X,
        FOOTER_LABEL_Y,
        FOOTER_LABEL_WIDTH,
        FOOTER_LABEL_HEIGHT,
        ID_CONTROL_NONE
    );

    control(
        dashboard,
        "BUTTON",
        "Exit",
        0,
        EXIT_BUTTON_X,
        EXIT_BUTTON_Y,
        EXIT_BUTTON_WIDTH,
        EXIT_BUTTON_HEIGHT,
        ID_BTN_EXIT
    );

    ShowWindow(dashboard, show);
    UpdateWindow(dashboard);

    /* Initial load of all rooms */
    showRecords("ALL ROOMS", "SELECT * FROM rooms ORDER BY room_id");

    /* Standard Windows message loop with dialog tab support for forms */
    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0) > 0) {
        if (form != NULL && IsDialogMessageA(form, &msg)) {
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    closeDatabase();
    return 0;
}