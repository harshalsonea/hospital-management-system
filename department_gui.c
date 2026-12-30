/*
 * ============================================================================
 * PROJECT     : ADVANCED HOSPITAL MANAGEMENT SYSTEM
 * TEAM        : GROUP 2
 * MODULE      : DEPARTMENT MANAGEMENT GUI
 * LANGUAGE    : C (Win32 API)
 * DATABASE    : MySQL 8.4
 * ============================================================================
 * DESCRIPTION :
 *     Provides a native Windows graphical user interface (GUI) for managing
 *     hospital department records using fictional data. Uses the existing
 *     database.h and database.c connection layer.
 *
 * KEY FEATURES :
 *     - Add new department (using parameterized prepared statements)
 *     - View all departments
 *     - Search department by ID
 *     - Rename existing department
 *     - View department capacity and bed reports
 *     - View doctors assigned to a specific department
 *     - Generate department statistics (doctors and rooms count)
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
#define DASHBOARD_WINDOW_CLASS    "DepartmentDashboard"
#define FORM_WINDOW_CLASS         "DepartmentEntryForm"
#define DASHBOARD_WINDOW_TITLE    "Hospital Management - Department Department"
#define APP_DIALOG_TITLE          "Department Management"
#define RESULT_DIALOG_TITLE       "Result"

/* Main dashboard window dimensions */
#define DASHBOARD_WIN_WIDTH       1050
#define DASHBOARD_WIN_HEIGHT      690

/* Child form window dimensions and position */
#define FORM_WIN_X                150
#define FORM_WIN_Y                150
#define FORM_WIN_WIDTH            490
#define FORM_WIN_HEIGHT           240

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
#define FORM_BUTTON_Y             130
#define FORM_BUTTON_WIDTH         125
#define FORM_BUTTON_HEIGHT        35
#define FORM_SAVE_BUTTON_X        165
#define FORM_CANCEL_BUTTON_X      310

/* Buffer sizes and input limits */
#define ID_BUFFER_SIZE            64
#define DEPT_NAME_BUFFER_SIZE     101
#define SQL_BUFFER_SIZE           256

#define MAX_ID_TEXT_LENGTH        10
#define MAX_DEPT_NAME_LENGTH      100
#define MAX_FORM_FIELDS           4

/* Environment variable names */
#define ENV_DB_USER               "HOSPITAL_DB_USER"
#define ENV_DB_PASSWORD           "HOSPITAL_DB_PASSWORD"

/* ============================================================================
 * CONTROL IDENTIFIERS & OPERATION MODES
 * ============================================================================ */

enum ControlIDs {
    ID_CONTROL_NONE           = 0,

    /* Dashboard button IDs */
    ID_BTN_ADD_DEPT           = 1,
    ID_BTN_VIEW_ALL           = 2,
    ID_BTN_SEARCH_DEPT        = 3,
    ID_BTN_RENAME_DEPT        = 4,
    ID_BTN_VIEW_CAPACITY      = 5,
    ID_BTN_VIEW_DOCTORS       = 6,
    ID_BTN_VIEW_BED_REPORT    = 7,
    ID_BTN_GENERATE_STATS     = 8,
    ID_BTN_EXIT               = 9,

    /* Child form button IDs */
    ID_FORM_SUBMIT            = 201,
    ID_FORM_CANCEL            = 202
};

enum FormModes {
    MODE_ADD_DEPT             = 1,
    MODE_SEARCH_DEPT          = 3,
    MODE_RENAME_DEPT          = 4,
    MODE_DEPT_DOCTORS         = 6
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

/* Core Department Operations */
static int saveDepartment(HWND owner, int updating);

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
 * CORE DEPARTMENT OPERATIONS
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : saveDepartment
 * Purpose  : Save a department name using a parameterized prepared statement.
 *            Only the common department_name column is edited; other columns
 *            retain their database defaults or existing values.
 * ----------------------------------------------------------------------------
 */
static int saveDepartment(HWND owner, int updating) {
    char name[DEPT_NAME_BUFFER_SIZE];
    int departmentId = 0;

    const char *sql = updating
        ? "UPDATE departments SET department_name=? WHERE department_id=?"
        : "INSERT INTO departments (department_name) VALUES (?)";

    GetWindowTextA(fields[updating ? 1 : 0], name, sizeof(name));

    if (name[0] == '\0' || strspn(name, " \t") == strlen(name)) {
        errorBox(owner, "Enter a department name.");
        return 0;
    }

    if (updating && !readId(fields[0], &departmentId)) {
        errorBox(owner, "Enter a valid department ID.");
        return 0;
    }

    unsigned long length = (unsigned long)strlen(name);
    MYSQL_BIND bind[2];
    memset(bind, 0, sizeof(bind));

    /* Bind department_name */
    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = name;
    bind[0].buffer_length = sizeof(name);
    bind[0].length = &length;

    /* Bind department_id (used when updating) */
    bind[1].buffer_type = MYSQL_TYPE_LONG;
    bind[1].buffer = &departmentId;

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (stmt == NULL) {
        errorBox(owner, "Cannot initialize statement.");
        return 0;
    }

    if (mysql_stmt_prepare(stmt, sql, (unsigned long)strlen(sql)) ||
        mysql_stmt_bind_param(stmt, bind) ||
        mysql_stmt_execute(stmt)) {
        errorBox(owner, mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        return 0;
    }

    const char *resultMsg = mysql_stmt_affected_rows(stmt)
        ? "Department saved successfully."
        : "No change: ID missing or name unchanged.";

    MessageBoxA(owner, resultMsg, RESULT_DIALOG_TITLE, MB_OK);
    mysql_stmt_close(stmt);
    return 1;
}

/* ============================================================================
 * CHILD FORM WINDOW PROCEDURE & LAUNCHER
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : formProc
 * Purpose  : Process child form submissions (Save, Search, Cancel). Numeric
 *            identifiers are validated before querying.
 * ----------------------------------------------------------------------------
 */
static LRESULT CALLBACK formProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_COMMAND: {
            int controlId = LOWORD(wp);

            if (controlId == ID_FORM_SUBMIT) {
                int id = 0;
                char sql[SQL_BUFFER_SIZE];

                if (mode == MODE_ADD_DEPT || mode == MODE_RENAME_DEPT) {
                    if (!saveDepartment(hwnd, mode == MODE_RENAME_DEPT)) {
                        return 0;
                    }
                    showRecords(
                        "ALL DEPARTMENTS",
                        "SELECT * FROM departments ORDER BY department_id"
                    );
                } else {
                    if (!readId(fields[0], &id)) {
                        errorBox(hwnd, "Invalid department ID.");
                        return 0;
                    }

                    if (mode == MODE_SEARCH_DEPT) {
                        snprintf(
                            sql,
                            sizeof(sql),
                            "SELECT * FROM departments WHERE department_id=%d",
                            id
                        );
                        showRecords("SEARCH RESULT", sql);
                    } else {
                        snprintf(
                            sql,
                            sizeof(sql),
                            "SELECT * FROM doctors WHERE department_id=%d",
                            id
                        );
                        showRecords("DEPARTMENT DOCTORS", sql);
                    }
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
 * Purpose  : Open the modal-like entry form corresponding to the selected
 *            dashboard action.
 * ----------------------------------------------------------------------------
 */
static void openForm(int operation) {
    const char *title =
        (operation == MODE_ADD_DEPT)
            ? "Add Department"
            : (operation == MODE_RENAME_DEPT)
                ? "Rename Department"
                : (operation == MODE_SEARCH_DEPT)
                    ? "Search Department"
                    : "Department Doctors";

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
        (operation == MODE_ADD_DEPT) ? "Department Name" : "Department ID",
        20,
        (operation == MODE_ADD_DEPT) ? MAX_DEPT_NAME_LENGTH : MAX_ID_TEXT_LENGTH
    );

    if (operation == MODE_RENAME_DEPT) {
        fields[1] = editField(form, "New Name", 60, MAX_DEPT_NAME_LENGTH);
    }

    const char *submitText =
        (operation == MODE_ADD_DEPT || operation == MODE_RENAME_DEPT)
            ? "Save"
            : "Search";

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
 * Purpose  : Route dashboard button actions to their corresponding database
 *            queries and data entry forms.
 * ----------------------------------------------------------------------------
 */
static LRESULT CALLBACK mainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_COMMAND: {
            switch (LOWORD(wp)) {
                case ID_BTN_ADD_DEPT:
                    openForm(MODE_ADD_DEPT);
                    break;

                case ID_BTN_VIEW_ALL:
                    showRecords(
                        "ALL DEPARTMENTS",
                        "SELECT * FROM departments ORDER BY department_id"
                    );
                    break;

                case ID_BTN_SEARCH_DEPT:
                    openForm(MODE_SEARCH_DEPT);
                    break;

                case ID_BTN_RENAME_DEPT:
                    showRecords("ALL DEPARTMENTS", "SELECT * FROM departments");
                    openForm(MODE_RENAME_DEPT);
                    break;

                case ID_BTN_VIEW_CAPACITY:
                    showRecords(
                        "DEPARTMENT CAPACITY",
                        "SELECT * FROM department_capacity"
                    );
                    break;

                case ID_BTN_VIEW_DOCTORS:
                    showRecords("DEPARTMENTS", "SELECT * FROM departments");
                    openForm(MODE_DEPT_DOCTORS);
                    break;

                case ID_BTN_VIEW_BED_REPORT:
                    showRecords(
                        "DEPARTMENT BED REPORT",
                        "SELECT * FROM department_bed_report"
                    );
                    break;

                case ID_BTN_GENERATE_STATS:
                    showRecords(
                        "DEPARTMENT STATISTICS",
                        "SELECT d.department_id, d.department_name, "
                        "(SELECT COUNT(*) FROM doctors x "
                        "WHERE x.department_id=d.department_id) AS doctors, "
                        "(SELECT COUNT(*) FROM rooms r "
                        "WHERE r.department_id=d.department_id) AS rooms "
                        "FROM departments d ORDER BY d.department_id"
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
        "Add New Department",
        "View All Departments",
        "Search Department",
        "Rename Department",
        "View Department Capacity",
        "View Department Doctors",
        "View Department Bed Report",
        "Generate Department Statistics"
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
        "MySQL Status: CONNECTED | Department Management (Demo)",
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
            ID_BTN_ADD_DEPT + i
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

    /* Initial load of all departments */
    showRecords("ALL DEPARTMENTS", "SELECT * FROM departments ORDER BY department_id");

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