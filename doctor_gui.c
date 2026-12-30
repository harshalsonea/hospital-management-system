/*
 * ============================================================================
 * PROJECT     : ADVANCED HOSPITAL MANAGEMENT SYSTEM
 * TEAM        : GROUP 2
 * MODULE      : DOCTOR MANAGEMENT GUI
 * LANGUAGE    : C (Win32 API)
 * DATABASE    : MySQL 8.4
 * ============================================================================
 * DESCRIPTION :
 *     Provides a native Windows graphical user interface (GUI) for managing
 *     hospital doctor records using fictional data. Uses the existing
 *     database.h and database.c connection layer.
 *
 * KEY FEATURES :
 *     - Add new doctor (using parameterized prepared statements)
 *     - View all doctors and available doctors
 *     - Search doctor by ID
 *     - Update doctor availability (Available / Busy)
 *     - View doctor schedules and leave records
 *     - Generate doctor availability summary reports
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
#define DASHBOARD_WINDOW_CLASS    "DoctorDashboard"
#define FORM_WINDOW_CLASS         "DoctorEntryForm"
#define DASHBOARD_WINDOW_TITLE    "Hospital Management - Doctor Department"
#define APP_DIALOG_TITLE          "Doctor Management"
#define SUCCESS_DIALOG_TITLE      "Success"
#define RESULT_DIALOG_TITLE       "Result"

/* Main dashboard window dimensions */
#define DASHBOARD_WIN_WIDTH       1050
#define DASHBOARD_WIN_HEIGHT      690

/* Child form window dimensions and position */
#define FORM_WIN_X                150
#define FORM_WIN_Y                150
#define FORM_WIN_WIDTH            490
#define FORM_WIN_HEIGHT           320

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
#define FORM_COMBO_HEIGHT         120
#define FORM_BUTTON_Y             210
#define FORM_BUTTON_WIDTH         125
#define FORM_BUTTON_HEIGHT        35
#define FORM_SAVE_BUTTON_X        165
#define FORM_CANCEL_BUTTON_X      310

/* Buffer sizes and input limits */
#define ID_BUFFER_SIZE            64
#define NAME_BUFFER_SIZE          101
#define SPEC_BUFFER_SIZE          101
#define PHONE_BUFFER_SIZE         21
#define SQL_BUFFER_SIZE           256

#define MAX_ID_TEXT_LENGTH        10
#define MAX_NAME_TEXT_LENGTH      100
#define MAX_SPEC_TEXT_LENGTH      100
#define MAX_PHONE_TEXT_LENGTH     20

#define MAX_FORM_FIELDS           4
#define AVAILABILITY_COUNT        2

/* Environment variable names */
#define ENV_DB_USER               "HOSPITAL_DB_USER"
#define ENV_DB_PASSWORD           "HOSPITAL_DB_PASSWORD"

/* ============================================================================
 * CONTROL IDENTIFIERS & OPERATION MODES
 * ============================================================================ */

enum ControlIDs {
    ID_CONTROL_NONE           = 0,

    /* Dashboard button IDs */
    ID_BTN_ADD_DOCTOR         = 1,
    ID_BTN_VIEW_ALL           = 2,
    ID_BTN_SEARCH_DOCTOR      = 3,
    ID_BTN_VIEW_AVAILABLE     = 4,
    ID_BTN_UPDATE_AVAIL       = 5,
    ID_BTN_VIEW_SCHEDULE      = 6,
    ID_BTN_VIEW_LEAVE         = 7,
    ID_BTN_GENERATE_REPORT    = 8,
    ID_BTN_EXIT               = 9,

    /* Child form button IDs */
    ID_FORM_SUBMIT            = 201,
    ID_FORM_CANCEL            = 202
};

enum FormModes {
    MODE_ADD_DOCTOR           = 1,
    MODE_SEARCH_DOCTOR        = 3,
    MODE_UPDATE_AVAILABILITY  = 5
};

/* ============================================================================
 * GLOBAL MODULE STATE
 * ============================================================================ */

/* Window handles for the dashboard, output panel, and active child form */
static HWND dashboard = NULL;
static HWND output = NULL;
static HWND form = NULL;
static HWND fields[MAX_FORM_FIELDS] = { NULL, NULL, NULL, NULL };

/* Shared font handle applied to all native Win32 controls */
static HFONT font = NULL;

/* Identifies which database operation the currently open form performs */
static int mode = 0;

/* Predefined doctor availability statuses matching the database schema */
static const char *availability[AVAILABILITY_COUNT] = {
    "Available",
    "Busy"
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

/* Core Doctor Operations */
static int addDoctor(HWND owner);
static int updateDoctor(HWND owner);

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
 * Purpose  : Create a labelled single-line text input with a character limit.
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
 * CORE DOCTOR OPERATIONS
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : addDoctor
 * Purpose  : Register a new doctor using bound prepared statement parameters
 *            instead of concatenated SQL strings.
 * ----------------------------------------------------------------------------
 */
static int addDoctor(HWND owner) {
    char name[NAME_BUFFER_SIZE];
    char specialization[SPEC_BUFFER_SIZE];
    char phone[PHONE_BUFFER_SIZE];
    int departmentId = 0;

    GetWindowTextA(fields[0], name, sizeof(name));
    GetWindowTextA(fields[1], specialization, sizeof(specialization));
    GetWindowTextA(fields[2], phone, sizeof(phone));

    if (name[0] == '\0' || specialization[0] == '\0' || !readId(fields[3], &departmentId)) {
        errorBox(owner, "Enter name, specialization and a valid department ID.");
        return 0;
    }

    const char *sql =
        "INSERT INTO doctors (doctor_name, specialization, phone, department_id) "
        "VALUES (?, ?, ?, ?)";

    MYSQL_BIND bind[4];
    memset(bind, 0, sizeof(bind));

    unsigned long lengths[3] = {
        (unsigned long)strlen(name),
        (unsigned long)strlen(specialization),
        (unsigned long)strlen(phone)
    };

    /* Bind doctor_name */
    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = name;
    bind[0].buffer_length = sizeof(name);
    bind[0].length = &lengths[0];

    /* Bind specialization */
    bind[1].buffer_type = MYSQL_TYPE_STRING;
    bind[1].buffer = specialization;
    bind[1].buffer_length = sizeof(specialization);
    bind[1].length = &lengths[1];

    /* Bind phone */
    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer = phone;
    bind[2].buffer_length = sizeof(phone);
    bind[2].length = &lengths[2];

    /* Bind department_id */
    bind[3].buffer_type = MYSQL_TYPE_LONG;
    bind[3].buffer = &departmentId;

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (stmt == NULL) {
        errorBox(owner, "Cannot initialize SQL statement.");
        return 0;
    }

    if (mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) ||
        mysql_stmt_bind_param(stmt, bind) ||
        mysql_stmt_execute(stmt)) {
        errorBox(owner, mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return 0;
    }

    mysql_stmt_close(stmt);
    MessageBoxA(owner, "Doctor registered successfully.", SUCCESS_DIALOG_TITLE, MB_OK);
    return 1;
}

/*
 * ----------------------------------------------------------------------------
 * Function : updateDoctor
 * Purpose  : Update doctor availability using only predefined status values.
 * ----------------------------------------------------------------------------
 */
static int updateDoctor(HWND owner) {
    int doctorId = 0;
    char sql[SQL_BUFFER_SIZE];

    if (!readId(fields[0], &doctorId)) {
        errorBox(owner, "Invalid doctor ID.");
        return 0;
    }

    int selected = (int)SendMessageA(fields[1], CB_GETCURSEL, 0, 0);
    if (selected < 0 || selected >= AVAILABILITY_COUNT) {
        return 0;
    }

    snprintf(
        sql,
        sizeof(sql),
        "UPDATE doctors SET availability='%s' WHERE doctor_id=%d",
        availability[selected],
        doctorId
    );

    if (mysql_query(conn, sql)) {
        errorBox(owner, mysql_error(conn));
        return 0;
    }

    const char *resultMsg = mysql_affected_rows(conn)
        ? "Availability updated."
        : "No change: ID not found or status already selected.";

    MessageBoxA(owner, resultMsg, RESULT_DIALOG_TITLE, MB_OK);
    return 1;
}

/* ============================================================================
 * CHILD FORM WINDOW PROCEDURE & LAUNCHER
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : formProc
 * Purpose  : Handles child form Save, Search, and Cancel commands and restores
 *            the main dashboard when closed.
 * ----------------------------------------------------------------------------
 */
static LRESULT CALLBACK formProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_COMMAND: {
            int controlId = LOWORD(wp);

            if (controlId == ID_FORM_SUBMIT) {
                int id = 0;
                char sql[SQL_BUFFER_SIZE];

                if (mode == MODE_ADD_DOCTOR && !addDoctor(hwnd)) {
                    return 0;
                }

                if (mode == MODE_UPDATE_AVAILABILITY && !updateDoctor(hwnd)) {
                    return 0;
                }

                if (mode == MODE_SEARCH_DOCTOR) {
                    if (!readId(fields[0], &id)) {
                        errorBox(hwnd, "Invalid doctor ID.");
                        return 0;
                    }

                    snprintf(
                        sql,
                        sizeof(sql),
                        "SELECT * FROM doctors WHERE doctor_id=%d",
                        id
                    );
                    showRecords("SEARCH RESULT", sql);
                } else {
                    showRecords(
                        "ALL DOCTORS",
                        "SELECT * FROM doctors ORDER BY doctor_id"
                    );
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
 * Purpose  : Display a dedicated modal-like data entry window for the selected
 *            doctor management operation.
 * ----------------------------------------------------------------------------
 */
static void openForm(int operation) {
    mode = operation;

    const char *title =
        (operation == MODE_ADD_DOCTOR)
            ? "Add New Doctor"
            : (operation == MODE_SEARCH_DOCTOR)
                ? "Search Doctor"
                : "Update Doctor Availability";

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

    if (operation == MODE_ADD_DOCTOR) {
        fields[0] = editField(form, "Doctor Name", 20, MAX_NAME_TEXT_LENGTH);
        fields[1] = editField(form, "Specialization", 60, MAX_SPEC_TEXT_LENGTH);
        fields[2] = editField(form, "Phone", 100, MAX_PHONE_TEXT_LENGTH);
        fields[3] = editField(form, "Department ID", 140, MAX_ID_TEXT_LENGTH);
    } else {
        fields[0] = editField(form, "Doctor ID", 20, MAX_ID_TEXT_LENGTH);

        if (operation == MODE_UPDATE_AVAILABILITY) {
            control(
                form,
                "STATIC",
                "Availability",
                0,
                FORM_LABEL_X,
                65,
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

            for (int i = 0; i < AVAILABILITY_COUNT; i++) {
                SendMessageA(fields[1], CB_ADDSTRING, 0, (LPARAM)availability[i]);
            }
            SendMessageA(fields[1], CB_SETCURSEL, 0, 0);
        }
    }

    const char *submitText = (operation == MODE_SEARCH_DOCTOR) ? "Search" : "Save";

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
 * Purpose  : Routes each dashboard button click to its corresponding database
 *            query or data entry form.
 * ----------------------------------------------------------------------------
 */
static LRESULT CALLBACK mainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_COMMAND: {
            switch (LOWORD(wp)) {
                case ID_BTN_ADD_DOCTOR:
                    showRecords("DEPARTMENTS", "SELECT * FROM departments");
                    openForm(MODE_ADD_DOCTOR);
                    break;

                case ID_BTN_VIEW_ALL:
                    showRecords(
                        "ALL DOCTORS",
                        "SELECT * FROM doctors ORDER BY doctor_id"
                    );
                    break;

                case ID_BTN_SEARCH_DOCTOR:
                    openForm(MODE_SEARCH_DOCTOR);
                    break;

                case ID_BTN_VIEW_AVAILABLE:
                    showRecords(
                        "AVAILABLE DOCTORS",
                        "SELECT * FROM available_doctors"
                    );
                    break;

                case ID_BTN_UPDATE_AVAIL:
                    showRecords("ALL DOCTORS", "SELECT * FROM doctors");
                    openForm(MODE_UPDATE_AVAILABILITY);
                    break;

                case ID_BTN_VIEW_SCHEDULE:
                    showRecords(
                        "DOCTOR SCHEDULE",
                        "SELECT * FROM doctor_schedule"
                    );
                    break;

                case ID_BTN_VIEW_LEAVE:
                    showRecords("DOCTOR LEAVE", "SELECT * FROM doctor_leave");
                    break;

                case ID_BTN_GENERATE_REPORT:
                    showRecords(
                        "DOCTOR STATISTICS",
                        "SELECT availability, COUNT(*) AS total "
                        "FROM doctors GROUP BY availability"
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
        "Add New Doctor",
        "View All Doctors",
        "Search Doctor",
        "View Available Doctors",
        "Update Doctor Availability",
        "View Doctor Schedule",
        "View Doctor Leave",
        "Generate Doctor Report"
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
        "MySQL Status: CONNECTED | Doctor Management (Demo)",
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
            ID_BTN_ADD_DOCTOR + i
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

    /* Initial load of all doctors */
    showRecords("ALL DOCTORS", "SELECT * FROM doctors ORDER BY doctor_id");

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