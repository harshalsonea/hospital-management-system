/*
 * ============================================================================
 * PROJECT     : ADVANCED HOSPITAL MANAGEMENT SYSTEM
 * TEAM        : GROUP 2
 * MODULE      : BED MANAGEMENT GUI
 * LANGUAGE    : C (Win32 API)
 * DATABASE    : MySQL 8.4
 * ============================================================================
 * DESCRIPTION :
 *     Provides a native Windows graphical user interface (GUI) for managing
 *     hospital bed records using fictional data. Uses the existing
 *     database.h and database.c connection layer.
 *
 * KEY FEATURES :
 *     - Add new bed to an existing room with spare planned capacity
 *       (uses hex-encoded SQL literal to prevent SQL injection)
 *     - View all beds, available beds, and occupied beds
 *     - Search bed by ID
 *     - Update bed status (Available / Maintenance / Cleaning / Reserved)
 *       with protection against modifying occupied or actively allocated beds
 *     - View bed allocations and bed transfer history
 *     - Generate bed statistics (bed count grouped by status)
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
#define DASHBOARD_WINDOW_CLASS    "BedDashboard"
#define FORM_WINDOW_CLASS         "BedEntryForm"
#define DASHBOARD_WINDOW_TITLE    "Hospital Management - Bed Management"
#define APP_DIALOG_TITLE          "Bed Management"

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
#define DASHBOARD_BUTTON_HEIGHT   44
#define DASHBOARD_BUTTON_START_Y  100
#define DASHBOARD_BUTTON_STEP_Y   52
#define DASHBOARD_BUTTON_COUNT    9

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
#define BED_NUM_BUFFER_SIZE       31
#define ESCAPED_HEX_BUFFER_SIZE   61
#define SMALL_SQL_BUFFER_SIZE     256
#define LARGE_SQL_BUFFER_SIZE     1024

#define MAX_ID_TEXT_LENGTH        10
#define MAX_BED_NUM_LENGTH        30

#define MAX_FORM_FIELDS           5
#define BED_STATUS_COUNT          4

/* Environment variable names */
#define ENV_DB_USER               "HOSPITAL_DB_USER"
#define ENV_DB_PASSWORD           "HOSPITAL_DB_PASSWORD"

/* ============================================================================
 * CONTROL IDENTIFIERS & OPERATION MODES
 * ============================================================================ */

enum ControlIDs {
    ID_CONTROL_NONE           = 0,

    /* Dashboard button IDs */
    ID_BTN_ADD_BED            = 1,
    ID_BTN_VIEW_ALL           = 2,
    ID_BTN_SEARCH_BED         = 3,
    ID_BTN_VIEW_AVAILABLE     = 4,
    ID_BTN_VIEW_OCCUPIED      = 5,
    ID_BTN_UPDATE_STATUS      = 6,
    ID_BTN_VIEW_ALLOCATIONS   = 7,
    ID_BTN_VIEW_TRANSFERS     = 8,
    ID_BTN_GENERATE_STATS     = 9,
    ID_BTN_EXIT               = 10,

    /* Child form button IDs */
    ID_FORM_SUBMIT            = 201,
    ID_FORM_CANCEL            = 202
};

enum FormModes {
    MODE_ADD_BED              = 1,
    MODE_SEARCH_BED           = 3,
    MODE_UPDATE_STATUS        = 6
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

/* Predefined manual bed statuses matching the database ENUM definition */
static const char *bedStatuses[BED_STATUS_COUNT] = {
    "Available",
    "Maintenance",
    "Cleaning",
    "Reserved"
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

/* Core Bed Operations */
static int saveBed(HWND owner);
static int updateBed(HWND owner, int id);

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
 * CORE BED OPERATIONS
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : saveBed
 * Purpose  : Add a bed only to an existing Available/Occupied room that has
 *            spare planned capacity and no duplicate bed number. The bed
 *            number is encoded as a hex SQL literal to prevent SQL injection.
 * ----------------------------------------------------------------------------
 */
static int saveBed(HWND owner) {
    char number[BED_NUM_BUFFER_SIZE];
    char encoded[ESCAPED_HEX_BUFFER_SIZE];
    char sql[LARGE_SQL_BUFFER_SIZE];
    int roomId = 0;

    GetWindowTextA(fields[0], number, sizeof(number));

    if (number[0] == '\0' || !readId(fields[1], &roomId)) {
        errorBox(owner, "Enter bed number and valid room ID.");
        return 0;
    }

    mysql_hex_string(encoded, number, (unsigned long)strlen(number));

    snprintf(
        sql,
        sizeof(sql),
        "INSERT INTO beds (room_id, bed_number) "
        "SELECT r.room_id, UNHEX('%s') FROM rooms r "
        "WHERE r.room_id=%d "
        "AND r.room_status IN ('Available','Occupied') "
        "AND (SELECT COUNT(*) FROM beds b WHERE b.room_id=r.room_id) < r.maximum_beds "
        "AND NOT EXISTS ("
        "SELECT 1 FROM beds b "
        "WHERE b.room_id=r.room_id AND b.bed_number=UNHEX('%s'))",
        encoded,
        roomId,
        encoded
    );

    if (mysql_query(conn, sql)) {
        errorBox(owner, mysql_error(conn));
        return 0;
    }

    if (mysql_affected_rows(conn) == 0) {
        errorBox(
            owner,
            "Check room ID, room status, capacity or duplicate bed number."
        );
        return 0;
    }

    return 1;
}

/*
 * ----------------------------------------------------------------------------
 * Function : updateBed
 * Purpose  : Update bed status using predefined values. Active allocations
 *            must be managed through admission operations, so manual changes
 *            cannot create or remove occupied beds.
 * ----------------------------------------------------------------------------
 */
static int updateBed(HWND owner, int id) {
    char sql[LARGE_SQL_BUFFER_SIZE];

    LRESULT choice = SendMessageA(fields[1], CB_GETCURSEL, 0, 0);
    if (choice < 0 || choice >= BED_STATUS_COUNT) {
        errorBox(owner, "Select a status.");
        return 0;
    }

    snprintf(
        sql,
        sizeof(sql),
        "UPDATE beds b SET bed_status='%s' "
        "WHERE bed_id=%d "
        "AND bed_status<>'Occupied' "
        "AND NOT EXISTS ("
        "SELECT 1 FROM bed_allocations a "
        "WHERE a.bed_id=b.bed_id AND a.allocation_status='Active')",
        bedStatuses[choice],
        id
    );

    if (mysql_query(conn, sql)) {
        errorBox(owner, mysql_error(conn));
        return 0;
    }

    if (mysql_affected_rows(conn) == 0) {
        errorBox(
            owner,
            "No change: check bed ID, existing status or active allocation."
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

                if (mode == MODE_ADD_BED) {
                    if (!saveBed(hwnd)) {
                        return 0;
                    }
                    showRecords(
                        "ALL BEDS",
                        "SELECT * FROM beds ORDER BY bed_id"
                    );
                } else {
                    if (!readId(fields[0], &id)) {
                        errorBox(hwnd, "Enter a valid bed ID.");
                        return 0;
                    }

                    if (mode == MODE_UPDATE_STATUS && !updateBed(hwnd, id)) {
                        return 0;
                    }

                    snprintf(
                        sql,
                        sizeof(sql),
                        "SELECT * FROM beds WHERE bed_id=%d",
                        id
                    );
                    showRecords("BED DETAILS", sql);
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
 *            bed management operation.
 * ----------------------------------------------------------------------------
 */
static void openForm(int operation) {
    const char *title =
        (operation == MODE_ADD_BED)
            ? "Add Bed"
            : (operation == MODE_UPDATE_STATUS)
                ? "Update Bed Status"
                : "Search Bed";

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
        (operation == MODE_ADD_BED) ? "Bed Number" : "Bed ID",
        20,
        (operation == MODE_ADD_BED) ? MAX_BED_NUM_LENGTH : MAX_ID_TEXT_LENGTH
    );

    if (operation == MODE_ADD_BED) {
        fields[1] = editField(form, "Room ID", 60, MAX_ID_TEXT_LENGTH);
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

        for (int i = 0; i < BED_STATUS_COUNT; i++) {
            SendMessageA(fields[1], CB_ADDSTRING, 0, (LPARAM)bedStatuses[i]);
        }
        SendMessageA(fields[1], CB_SETCURSEL, 0, 0);
    }

    const char *submitText = (operation == MODE_SEARCH_BED) ? "Search" : "Save";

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
 * Purpose  : Route the nine dashboard button actions to their corresponding
 *            database queries and entry forms.
 * ----------------------------------------------------------------------------
 */
static LRESULT CALLBACK mainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_COMMAND: {
            switch (LOWORD(wp)) {
                case ID_BTN_ADD_BED:
                    openForm(MODE_ADD_BED);
                    break;

                case ID_BTN_VIEW_ALL:
                    showRecords(
                        "ALL BEDS",
                        "SELECT * FROM beds ORDER BY bed_id"
                    );
                    break;

                case ID_BTN_SEARCH_BED:
                    openForm(MODE_SEARCH_BED);
                    break;

                case ID_BTN_VIEW_AVAILABLE:
                    showRecords(
                        "AVAILABLE BEDS",
                        "SELECT * FROM available_beds"
                    );
                    break;

                case ID_BTN_VIEW_OCCUPIED:
                    showRecords(
                        "OCCUPIED BEDS",
                        "SELECT * FROM beds WHERE bed_status='Occupied'"
                    );
                    break;

                case ID_BTN_UPDATE_STATUS:
                    openForm(MODE_UPDATE_STATUS);
                    break;

                case ID_BTN_VIEW_ALLOCATIONS:
                    showRecords(
                        "BED ALLOCATIONS",
                        "SELECT * FROM bed_allocations"
                    );
                    break;

                case ID_BTN_VIEW_TRANSFERS:
                    showRecords(
                        "BED TRANSFER HISTORY",
                        "SELECT * FROM bed_transfers"
                    );
                    break;

                case ID_BTN_GENERATE_STATS:
                    showRecords(
                        "BED STATISTICS",
                        "SELECT bed_status, COUNT(*) AS total_beds "
                        "FROM beds GROUP BY bed_status"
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
        "Add New Bed",
        "View All Beds",
        "Search Bed",
        "View Available Beds",
        "View Occupied Beds",
        "Update Bed Status",
        "View Bed Allocations",
        "View Bed Transfer History",
        "Generate Bed Statistics"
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
        "MySQL Status: CONNECTED | Bed Management (Demo)",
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
            ID_BTN_ADD_BED + i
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

    /* Initial load of all beds */
    showRecords("ALL BEDS", "SELECT * FROM beds ORDER BY bed_id");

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