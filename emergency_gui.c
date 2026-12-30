/*
 * ============================================================================
 * PROJECT     : ADVANCED HOSPITAL MANAGEMENT SYSTEM
 * TEAM        : GROUP 2
 * MODULE      : EMERGENCY MANAGEMENT GUI
 * LANGUAGE    : C (Win32 API)
 * DATABASE    : MySQL 8.4
 * ============================================================================
 * DESCRIPTION :
 *     Provides a native Windows graphical user interface (GUI) for managing
 *     hospital emergency department records using fictional patient data.
 *
 * KEY FEATURES :
 *     - Emergency case registration (using parameterized prepared statements)
 *     - View all, active, critical, and completed emergency cases
 *     - Search emergency case by ID
 *     - Assign available doctors to active emergency cases
 *     - Atomic status updates with row-level locking and history logging
 *     - View emergency audit history
 *     - Generate summary status reports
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
#define MAIN_WINDOW_CLASS         "EmergencyMain"
#define FORM_WINDOW_CLASS         "EmergencyForm"
#define MAIN_WINDOW_TITLE         "Hospital Management - Emergency Department"
#define APP_DIALOG_TITLE          "Emergency Management"
#define SUCCESS_DIALOG_TITLE      "Success"

/* Main dashboard window dimensions */
#define MAIN_WIN_WIDTH            890
#define MAIN_WIN_HEIGHT           600

/* Child form window dimensions */
#define FORM_WIN_WIDTH            490
#define FORM_WIN_HEIGHT           310

/* Control layout dimensions */
#define DASHBOARD_MARGIN_X        20
#define DASHBOARD_HEADER_WIDTH    850
#define DASHBOARD_BUTTON_WIDTH    275
#define DASHBOARD_BUTTON_HEIGHT   36
#define DASHBOARD_BUTTON_START_Y  85
#define DASHBOARD_BUTTON_STEP_Y   42
#define DASHBOARD_BUTTON_COUNT    10

#define OUTPUT_PANEL_X            310
#define OUTPUT_PANEL_Y            85
#define OUTPUT_PANEL_WIDTH        540
#define OUTPUT_PANEL_HEIGHT       420
#define OUTPUT_TEXT_MAX_LIMIT     2000000

#define EXIT_BUTTON_X             720
#define EXIT_BUTTON_Y             515
#define EXIT_BUTTON_WIDTH         130
#define EXIT_BUTTON_HEIGHT        32

#define FORM_LABEL_X              15
#define FORM_LABEL_WIDTH          145
#define FORM_LABEL_HEIGHT         25
#define FORM_INPUT_X              165
#define FORM_INPUT_WIDTH          285
#define FORM_EDIT_HEIGHT          26
#define FORM_COMBO_HEIGHT         180
#define FORM_BUTTON_Y             205
#define FORM_BUTTON_WIDTH         130
#define FORM_BUTTON_HEIGHT        35
#define FORM_SAVE_BUTTON_X        165
#define FORM_CANCEL_BUTTON_X      320

/* Buffer sizes and input limits */
#define ID_BUFFER_SIZE            64
#define TYPE_BUFFER_SIZE          151
#define DESC_BUFFER_SIZE          256
#define SMALL_QUERY_BUFFER_SIZE   512
#define LARGE_QUERY_BUFFER_SIZE   1024

#define MAX_ID_TEXT_LENGTH        10
#define MAX_TYPE_TEXT_LENGTH      150
#define MAX_DESC_TEXT_LENGTH      255

#define MAX_FORM_FIELDS           4
#define SEVERITY_COUNT            4
#define STATUS_COUNT              5

/* Font settings */
#define UI_FONT_HEIGHT            17
#define UI_FONT_NAME              "Segoe UI"

/* Environment variable names */
#define ENV_DB_USER               "HOSPITAL_DB_USER"
#define ENV_DB_PASSWORD           "HOSPITAL_DB_PASSWORD"

/* ============================================================================
 * CONTROL IDENTIFIERS & OPERATION MODES
 * ============================================================================ */

enum ControlIDs {
    ID_CONTROL_NONE        = 0,
    ID_FORM_SUBMIT         = 1,
    ID_FORM_CANCEL         = 2,

    ID_BTN_REGISTER        = 101,
    ID_BTN_VIEW_ALL        = 102,
    ID_BTN_SEARCH          = 103,
    ID_BTN_VIEW_CRITICAL   = 104,
    ID_BTN_ASSIGN_DOCTOR   = 105,
    ID_BTN_UPDATE_STATUS   = 106,
    ID_BTN_VIEW_ACTIVE     = 107,
    ID_BTN_VIEW_HISTORY    = 108,
    ID_BTN_VIEW_COMPLETED  = 109,
    ID_BTN_GENERATE_REPORT = 110,
    ID_BTN_EXIT            = 111
};

enum FormModes {
    MODE_REGISTER_CASE     = 1,
    MODE_SEARCH_CASE       = 3,
    MODE_ASSIGN_DOCTOR     = 5,
    MODE_UPDATE_STATUS     = 6
};

/* ============================================================================
 * GLOBAL MODULE STATE
 * ============================================================================ */

/* Window handles for the dashboard, output panel, and active child form */
static HWND output = NULL;
static HWND fields[MAX_FORM_FIELDS] = { NULL, NULL, NULL, NULL };
static HWND form = NULL;
static HWND mainWindow = NULL;

/* Shared font handle applied to all native Win32 controls */
static HFONT font = NULL;

/* Identifies which database operation the currently open form performs */
static int mode = 0;

/* Stored severity labels for demonstration records (not clinical triage) */
static const char *severity[SEVERITY_COUNT] = {
    "Low",
    "Medium",
    "High",
    "Critical"
};

/* Allowed status values matching the database ENUM definition */
static const char *statuses[STATUS_COUNT] = {
    "Waiting",
    "In Treatment",
    "Admitted",
    "Transferred",
    "Discharged"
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
static HWND edit(HWND parent, const char *label, int y, int limit);
static HWND combo(
    HWND parent,
    const char *label,
    int y,
    const char **items,
    int count
);
static void append(const char *text);
static void error(HWND parent, const char *message);
static void openForm(int action, const char *title);

/* Input Validation Helpers */
static int idValue(HWND field, int *id);

/* Database Utility Helpers */
static int query(HWND parent, const char *sql);
static int changed(HWND parent, const char *sql);
static int commit(HWND parent);
static void display(const char *title, const char *sql);
static void all(void);

/* Core Emergency Operations */
static int registerCase(HWND parent, int patientId);
static int updateStatus(HWND parent, int emergencyId);

/* Window Procedures */
static LRESULT CALLBACK formProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
static LRESULT CALLBACK mainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

/* ============================================================================
 * UI HELPER FUNCTIONS
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : control
 * Purpose  : Create a native Win32 child control and apply the shared font.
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
        GetModuleHandle(NULL),
        NULL
    );

    if (child != NULL && font != NULL) {
        SendMessageA(child, WM_SETFONT, (WPARAM)font, TRUE);
    }

    return child;
}

/*
 * ----------------------------------------------------------------------------
 * Function : append
 * Purpose  : Append text to the end of the scrollable output panel.
 * ----------------------------------------------------------------------------
 */
static void append(const char *text) {
    if (output == NULL || text == NULL) {
        return;
    }

    int length = GetWindowTextLengthA(output);
    SendMessageA(output, EM_SETSEL, (WPARAM)length, (LPARAM)length);
    SendMessageA(output, EM_REPLACESEL, FALSE, (LPARAM)text);
}

/*
 * ----------------------------------------------------------------------------
 * Function : error
 * Purpose  : Present an application or database error in a message box.
 * ----------------------------------------------------------------------------
 */
static void error(HWND parent, const char *message) {
    MessageBoxA(
        parent,
        message ? message : "An unknown error occurred.",
        APP_DIALOG_TITLE,
        MB_OK | MB_ICONERROR
    );
}

/*
 * ----------------------------------------------------------------------------
 * Function : edit
 * Purpose  : Create a labelled single-line text input with a length limit.
 * ----------------------------------------------------------------------------
 */
static HWND edit(HWND parent, const char *label, int y, int limit) {
    control(
        parent,
        "STATIC",
        label,
        0,
        FORM_LABEL_X,
        y,
        FORM_LABEL_WIDTH,
        FORM_LABEL_HEIGHT,
        ID_CONTROL_NONE
    );

    HWND input = control(
        parent,
        "EDIT",
        "",
        WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL,
        FORM_INPUT_X,
        y,
        FORM_INPUT_WIDTH,
        FORM_EDIT_HEIGHT,
        ID_CONTROL_NONE
    );

    SendMessageA(input, EM_SETLIMITTEXT, (WPARAM)limit, 0);
    return input;
}

/*
 * ----------------------------------------------------------------------------
 * Function : combo
 * Purpose  : Create a labelled dropdown populated with fixed options.
 * ----------------------------------------------------------------------------
 */
static HWND combo(
    HWND parent,
    const char *label,
    int y,
    const char **items,
    int count
) {
    control(
        parent,
        "STATIC",
        label,
        0,
        FORM_LABEL_X,
        y,
        FORM_LABEL_WIDTH,
        FORM_LABEL_HEIGHT,
        ID_CONTROL_NONE
    );

    HWND dropdown = control(
        parent,
        "COMBOBOX",
        "",
        CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP,
        FORM_INPUT_X,
        y,
        FORM_INPUT_WIDTH,
        FORM_COMBO_HEIGHT,
        ID_CONTROL_NONE
    );

    for (int i = 0; i < count; i++) {
        SendMessageA(dropdown, CB_ADDSTRING, 0, (LPARAM)items[i]);
    }

    return dropdown;
}

/* ============================================================================
 * INPUT VALIDATION HELPERS
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : idValue
 * Purpose  : Parse an input field into a positive integer ID. Rejects empty,
 *            non-numeric, zero, negative, or overflowing values.
 * ----------------------------------------------------------------------------
 */
static int idValue(HWND field, int *id) {
    char buffer[ID_BUFFER_SIZE];
    char *end = NULL;

    GetWindowTextA(field, buffer, sizeof(buffer));

    long parsed = strtol(buffer, &end, 10);
    if (end == buffer || *end != '\0' || parsed <= 0 || parsed > INT_MAX) {
        return 0;
    }

    *id = (int)parsed;
    return 1;
}

/* ============================================================================
 * DATABASE UTILITY HELPERS
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : query
 * Purpose  : Execute a SQL statement and return 0 if MySQL reports an error.
 * ----------------------------------------------------------------------------
 */
static int query(HWND parent, const char *sql) {
    if (mysql_query(conn, sql)) {
        error(parent, mysql_error(conn));
        return 0;
    }
    return 1;
}

/*
 * ----------------------------------------------------------------------------
 * Function : changed
 * Purpose  : Execute a SQL modification query and require exactly 1 row
 *            to be affected.
 * ----------------------------------------------------------------------------
 */
static int changed(HWND parent, const char *sql) {
    if (!query(parent, sql)) {
        return 0;
    }

    if (mysql_affected_rows(conn) != 1) {
        error(parent, "No matching record or no change. Check IDs and status.");
        return 0;
    }

    return 1;
}

/*
 * ----------------------------------------------------------------------------
 * Function : commit
 * Purpose  : Commit the active MySQL transaction; attempt rollback on failure.
 * ----------------------------------------------------------------------------
 */
static int commit(HWND parent) {
    if (mysql_commit(conn)) {
        error(parent, mysql_error(conn));
        mysql_rollback(conn);
        return 0;
    }
    return 1;
}

/*
 * ----------------------------------------------------------------------------
 * Function : display
 * Purpose  : Run a SELECT query, render all column names and row values into
 *            the output panel, and release the MySQL result set.
 * ----------------------------------------------------------------------------
 */
static void display(const char *title, const char *sql) {
    SetWindowTextA(output, "");
    append(title);
    append("\r\n================================\r\n");

    if (!query(mainWindow, sql)) {
        return;
    }

    MYSQL_RES *result = mysql_store_result(conn);
    if (result == NULL) {
        error(mainWindow, mysql_error(conn));
        return;
    }

    MYSQL_FIELD *fieldsMeta = mysql_fetch_fields(result);
    unsigned int numFields = mysql_num_fields(result);
    MYSQL_ROW row;

    if (mysql_num_rows(result) == 0) {
        append("No records found.\r\n");
    }

    while ((row = mysql_fetch_row(result)) != NULL) {
        for (unsigned int i = 0; i < numFields; i++) {
            append(fieldsMeta[i].name);
            append(": ");
            append(row[i] != NULL ? row[i] : "NULL");
            append("\r\n");
        }
        append("--------------------------------\r\n");
    }

    mysql_free_result(result);

    /* Scroll back to the top of the output panel */
    SendMessageA(output, EM_SETSEL, 0, 0);
    SendMessageA(output, EM_SCROLLCARET, 0, 0);
}

/*
 * ----------------------------------------------------------------------------
 * Function : all
 * Purpose  : Refresh the dashboard with the complete emergency case listing.
 * ----------------------------------------------------------------------------
 */
static void all(void) {
    display(
        "ALL EMERGENCY CASES",
        "SELECT * FROM emergency_cases ORDER BY emergency_id DESC"
    );
}

/* ============================================================================
 * CORE EMERGENCY OPERATIONS
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : registerCase
 * Purpose  : Read registration form fields, bind user text safely with a
 *            prepared statement, insert the case and initial history entry
 *            within a single atomic transaction.
 * ----------------------------------------------------------------------------
 */
static int registerCase(HWND parent, int patientId) {
    char type[TYPE_BUFFER_SIZE];
    char desc[DESC_BUFFER_SIZE];
    char sqlHistory[SMALL_QUERY_BUFFER_SIZE];

    GetWindowTextA(fields[1], type, sizeof(type));
    GetWindowTextA(fields[2], desc, sizeof(desc));

    int severityIndex = (int)SendMessageA(fields[3], CB_GETCURSEL, 0, 0);
    if (type[0] == '\0' || severityIndex < 0 || severityIndex >= SEVERITY_COUNT) {
        error(parent, "Enter emergency type and select severity.");
        return 0;
    }

    const char *insertSql =
        "INSERT INTO emergency_cases("
        "patient_id, emergency_type, description, severity, case_status"
        ") VALUES(?, ?, ?, ?, 'Waiting')";

    MYSQL_STMT *stmt = mysql_stmt_init(conn);
    if (stmt == NULL) {
        error(parent, "Cannot initialize statement.");
        return 0;
    }

    MYSQL_BIND bind[4];
    memset(bind, 0, sizeof(bind));

    unsigned long lengths[3] = {
        (unsigned long)strlen(type),
        (unsigned long)strlen(desc),
        (unsigned long)strlen(severity[severityIndex])
    };

    /* Bind patient_id */
    bind[0].buffer_type = MYSQL_TYPE_LONG;
    bind[0].buffer = &patientId;

    /* Bind string fields: type, description, severity */
    char *values[3] = {
        type,
        desc,
        (char *)severity[severityIndex]
    };

    for (int i = 0; i < 3; i++) {
        bind[i + 1].buffer_type = MYSQL_TYPE_STRING;
        bind[i + 1].buffer = values[i];
        bind[i + 1].buffer_length = lengths[i];
        bind[i + 1].length = &lengths[i];
    }

    if (!query(parent, "START TRANSACTION")) {
        mysql_stmt_close(stmt);
        return 0;
    }

    if (mysql_stmt_prepare(stmt, insertSql, (unsigned long)strlen(insertSql)) ||
        mysql_stmt_bind_param(stmt, bind) ||
        mysql_stmt_execute(stmt)) {
        error(parent, mysql_stmt_error(stmt));
        mysql_stmt_close(stmt);
        mysql_rollback(conn);
        return 0;
    }

    unsigned long long emergencyId = mysql_stmt_insert_id(stmt);
    mysql_stmt_close(stmt);

    snprintf(
        sqlHistory,
        sizeof(sqlHistory),
        "INSERT INTO emergency_history("
        "emergency_id, previous_status, new_status, remarks"
        ") VALUES(%llu, NULL, 'Waiting', 'Emergency case registered')",
        emergencyId
    );

    if (!query(parent, sqlHistory)) {
        mysql_rollback(conn);
        return 0;
    }

    return commit(parent);
}

/*
 * ----------------------------------------------------------------------------
 * Function : updateStatus
 * Purpose  : Lock an active emergency case (Waiting / In Treatment), log the
 *            transition in emergency_history, validate business rules, and
 *            commit atomically.
 * ----------------------------------------------------------------------------
 */
static int updateStatus(HWND parent, int emergencyId) {
    char sql[LARGE_QUERY_BUFFER_SIZE];

    int statusIndex = (int)SendMessageA(fields[1], CB_GETCURSEL, 0, 0);
    if (statusIndex < 0 || statusIndex >= STATUS_COUNT) {
        error(parent, "Select a status.");
        return 0;
    }

    const char *newStatus = statuses[statusIndex];

    if (!query(parent, "START TRANSACTION")) {
        return 0;
    }

    /* Row-level lock on active case */
    snprintf(
        sql,
        sizeof(sql),
        "SELECT emergency_id FROM emergency_cases "
        "WHERE emergency_id=%d AND case_status IN ('Waiting','In Treatment') "
        "FOR UPDATE",
        emergencyId
    );

    if (!query(parent, sql)) {
        mysql_rollback(conn);
        return 0;
    }

    MYSQL_RES *result = mysql_store_result(conn);
    if (result == NULL) {
        mysql_rollback(conn);
        return 0;
    }

    int found = (mysql_num_rows(result) == 1);
    mysql_free_result(result);

    if (!found) {
        error(parent, "Active case not found.");
        mysql_rollback(conn);
        return 0;
    }

    /* Record history before updating case status */
    snprintf(
        sql,
        sizeof(sql),
        "INSERT INTO emergency_history("
        "emergency_id, previous_status, new_status, remarks"
        ") SELECT emergency_id, case_status, '%s', 'Status updated' "
        "FROM emergency_cases "
        "WHERE emergency_id=%d AND case_status<>'%s'",
        newStatus,
        emergencyId,
        newStatus
    );

    if (!changed(parent, sql)) {
        mysql_rollback(conn);
        return 0;
    }

    /* Apply validated status transition */
    snprintf(
        sql,
        sizeof(sql),
        "UPDATE emergency_cases SET case_status='%s' "
        "WHERE emergency_id=%d "
        "AND ('%s'<>'In Treatment' OR doctor_id IS NOT NULL) "
        "AND ('%s'<>'Admitted' OR EXISTS("
        "SELECT 1 FROM admissions a "
        "WHERE a.patient_id=emergency_cases.patient_id "
        "AND a.admission_status='Admitted'))",
        newStatus,
        emergencyId,
        newStatus,
        newStatus
    );

    if (!changed(parent, sql)) {
        mysql_rollback(conn);
        return 0;
    }

    return commit(parent);
}

/* ============================================================================
 * CHILD FORM WINDOW PROCEDURE & LAUNCHER
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : formProc
 * Purpose  : Handles creation of dynamic form inputs, Save/Search/Cancel
 *            actions, and restoring the main dashboard on close.
 * ----------------------------------------------------------------------------
 */
static LRESULT CALLBACK formProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE: {
            const char *idLabel =
                (mode == MODE_REGISTER_CASE) ? "Patient ID" : "Emergency ID";
            fields[0] = edit(hwnd, idLabel, 20, MAX_ID_TEXT_LENGTH);

            if (mode == MODE_REGISTER_CASE) {
                fields[1] = edit(hwnd, "Emergency type", 60, MAX_TYPE_TEXT_LENGTH);
                fields[2] = edit(hwnd, "Description", 100, MAX_DESC_TEXT_LENGTH);
                fields[3] = combo(
                    hwnd,
                    "Severity (demo)",
                    140,
                    severity,
                    SEVERITY_COUNT
                );
            } else if (mode == MODE_ASSIGN_DOCTOR) {
                fields[1] = edit(hwnd, "Doctor ID", 60, MAX_ID_TEXT_LENGTH);
            } else if (mode == MODE_UPDATE_STATUS) {
                fields[1] = combo(
                    hwnd,
                    "New status",
                    60,
                    statuses,
                    STATUS_COUNT
                );
            }

            const char *submitText =
                (mode == MODE_SEARCH_CASE) ? "Search" : "Save";

            control(
                hwnd,
                "BUTTON",
                submitText,
                WS_TABSTOP,
                FORM_SAVE_BUTTON_X,
                FORM_BUTTON_Y,
                FORM_BUTTON_WIDTH,
                FORM_BUTTON_HEIGHT,
                ID_FORM_SUBMIT
            );

            control(
                hwnd,
                "BUTTON",
                "Cancel",
                WS_TABSTOP,
                FORM_CANCEL_BUTTON_X,
                FORM_BUTTON_Y,
                FORM_BUTTON_WIDTH,
                FORM_BUTTON_HEIGHT,
                ID_FORM_CANCEL
            );
            return 0;
        }

        case WM_COMMAND: {
            int controlId = LOWORD(wp);

            if (controlId == ID_FORM_CANCEL) {
                DestroyWindow(hwnd);
                return 0;
            }

            if (controlId == ID_FORM_SUBMIT) {
                int id = 0;
                int doctorId = 0;
                int ok = 0;
                char sql[LARGE_QUERY_BUFFER_SIZE];

                if (!idValue(fields[0], &id)) {
                    error(hwnd, "Enter a valid positive ID.");
                    return 0;
                }

                if (mode == MODE_REGISTER_CASE) {
                    ok = registerCase(hwnd, id);
                } else if (mode == MODE_SEARCH_CASE) {
                    snprintf(
                        sql,
                        sizeof(sql),
                        "SELECT * FROM emergency_cases WHERE emergency_id=%d",
                        id
                    );
                    DestroyWindow(hwnd);
                    display("SEARCH RESULT", sql);
                    return 0;
                } else if (mode == MODE_ASSIGN_DOCTOR) {
                    if (!idValue(fields[1], &doctorId)) {
                        error(hwnd, "Enter valid doctor ID.");
                        return 0;
                    }

                    snprintf(
                        sql,
                        sizeof(sql),
                        "UPDATE emergency_cases e "
                        "JOIN doctors d ON d.doctor_id=%d "
                        "JOIN available_doctors av ON av.doctor_id=d.doctor_id "
                        "SET e.doctor_id=d.doctor_id, "
                        "e.department_id=d.department_id "
                        "WHERE e.emergency_id=%d "
                        "AND e.case_status IN ('Waiting','In Treatment')",
                        doctorId,
                        id
                    );
                    ok = changed(hwnd, sql);
                } else if (mode == MODE_UPDATE_STATUS) {
                    ok = updateStatus(hwnd, id);
                }

                if (ok) {
                    MessageBoxA(
                        hwnd,
                        "Record saved successfully.",
                        SUCCESS_DIALOG_TITLE,
                        MB_OK | MB_ICONINFORMATION
                    );
                    DestroyWindow(hwnd);
                    all();
                }
                return 0;
            }
            break;
        }

        case WM_DESTROY:
            form = NULL;
            EnableWindow(mainWindow, TRUE);
            SetActiveWindow(mainWindow);
            return 0;
    }

    return DefWindowProcA(hwnd, msg, wp, lp);
}

/*
 * ----------------------------------------------------------------------------
 * Function : openForm
 * Purpose  : Open a single owned modal-like form window and disable the main
 *            dashboard until the form is closed.
 * ----------------------------------------------------------------------------
 */
static void openForm(int action, const char *title) {
    if (form != NULL) {
        return;
    }

    mode = action;
    form = CreateWindowA(
        FORM_WINDOW_CLASS,
        title,
        WS_CAPTION | WS_SYSMENU | WS_POPUP | WS_VISIBLE,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        FORM_WIN_WIDTH,
        FORM_WIN_HEIGHT,
        mainWindow,
        NULL,
        GetModuleHandle(NULL),
        NULL
    );

    if (form != NULL) {
        EnableWindow(mainWindow, FALSE);
        SetFocus(fields[0]);
    } else {
        error(mainWindow, "Cannot open form.");
    }
}

/* ============================================================================
 * MAIN DASHBOARD WINDOW PROCEDURE
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : mainProc
 * Purpose  : Builds the main Emergency Department dashboard and dispatches
 *            each button click to its corresponding database query or form.
 * ----------------------------------------------------------------------------
 */
static LRESULT CALLBACK mainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    static const char *buttons[DASHBOARD_BUTTON_COUNT] = {
        "Register Emergency Case",
        "View All Emergency Cases",
        "Search Emergency Case",
        "View Critical Cases",
        "Assign Emergency Doctor",
        "Update Emergency Status",
        "View Active Cases",
        "View Emergency History",
        "View Completed Cases",
        "Generate Emergency Report"
    };

    switch (msg) {
        case WM_CREATE: {
            font = CreateFontA(
                UI_FONT_HEIGHT,
                0,
                0,
                0,
                FW_NORMAL,
                0,
                0,
                0,
                DEFAULT_CHARSET,
                0,
                0,
                0,
                0,
                UI_FONT_NAME
            );

            control(
                hwnd,
                "STATIC",
                "HOSPITAL MANAGEMENT SYSTEM | GROUP 2",
                0,
                DASHBOARD_MARGIN_X,
                15,
                DASHBOARD_HEADER_WIDTH,
                30,
                ID_CONTROL_NONE
            );

            control(
                hwnd,
                "STATIC",
                "MySQL Status: CONNECTED | Emergency Management (Demo)",
                0,
                DASHBOARD_MARGIN_X,
                48,
                DASHBOARD_HEADER_WIDTH,
                25,
                ID_CONTROL_NONE
            );

            for (int i = 0; i < DASHBOARD_BUTTON_COUNT; i++) {
                control(
                    hwnd,
                    "BUTTON",
                    buttons[i],
                    WS_TABSTOP,
                    DASHBOARD_MARGIN_X,
                    DASHBOARD_BUTTON_START_Y + (i * DASHBOARD_BUTTON_STEP_Y),
                    DASHBOARD_BUTTON_WIDTH,
                    DASHBOARD_BUTTON_HEIGHT,
                    ID_BTN_REGISTER + i
                );
            }

            output = control(
                hwnd,
                "EDIT",
                "Select an operation.",
                WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
                OUTPUT_PANEL_X,
                OUTPUT_PANEL_Y,
                OUTPUT_PANEL_WIDTH,
                OUTPUT_PANEL_HEIGHT,
                ID_CONTROL_NONE
            );

            SendMessageA(output, EM_SETLIMITTEXT, OUTPUT_TEXT_MAX_LIMIT, 0);

            control(
                hwnd,
                "BUTTON",
                "Exit",
                0,
                EXIT_BUTTON_X,
                EXIT_BUTTON_Y,
                EXIT_BUTTON_WIDTH,
                EXIT_BUTTON_HEIGHT,
                ID_BTN_EXIT
            );
            return 0;
        }

        case WM_COMMAND: {
            switch (LOWORD(wp)) {
                case ID_BTN_REGISTER:
                    display(
                        "REGISTERED PATIENTS",
                        "SELECT patient_id, patient_name FROM patients ORDER BY patient_id"
                    );
                    openForm(MODE_REGISTER_CASE, "Register Emergency Case");
                    break;

                case ID_BTN_VIEW_ALL:
                    all();
                    break;

                case ID_BTN_SEARCH:
                    openForm(MODE_SEARCH_CASE, "Search Emergency Case");
                    break;

                case ID_BTN_VIEW_CRITICAL:
                    display(
                        "CRITICAL CASES",
                        "SELECT * FROM emergency_cases "
                        "WHERE severity='Critical' "
                        "AND case_status IN ('Waiting','In Treatment') "
                        "ORDER BY arrival_time"
                    );
                    break;

                case ID_BTN_ASSIGN_DOCTOR:
                    display(
                        "AVAILABLE DOCTORS",
                        "SELECT * FROM available_doctors"
                    );
                    openForm(MODE_ASSIGN_DOCTOR, "Assign Emergency Doctor");
                    break;

                case ID_BTN_UPDATE_STATUS:
                    display(
                        "ACTIVE CASES",
                        "SELECT * FROM emergency_cases "
                        "WHERE case_status IN ('Waiting','In Treatment')"
                    );
                    openForm(MODE_UPDATE_STATUS, "Update Emergency Status");
                    break;

                case ID_BTN_VIEW_ACTIVE:
                    display(
                        "ACTIVE CASES",
                        "SELECT * FROM emergency_cases "
                        "WHERE case_status IN ('Waiting','In Treatment') "
                        "ORDER BY arrival_time"
                    );
                    break;

                case ID_BTN_VIEW_HISTORY:
                    display(
                        "HISTORY",
                        "SELECT * FROM emergency_history ORDER BY updated_at DESC"
                    );
                    break;

                case ID_BTN_VIEW_COMPLETED:
                    display(
                        "COMPLETED CASES",
                        "SELECT * FROM emergency_cases "
                        "WHERE case_status IN ('Admitted','Transferred','Discharged')"
                    );
                    break;

                case ID_BTN_GENERATE_REPORT:
                    display(
                        "STATISTICS",
                        "SELECT case_status, COUNT(*) AS total "
                        "FROM emergency_cases GROUP BY case_status"
                    );
                    break;

                case ID_BTN_EXIT:
                    DestroyWindow(hwnd);
                    break;
            }
            return 0;
        }

        case WM_DESTROY:
            if (font != NULL) {
                DeleteObject(font);
                font = NULL;
            }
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
 *            MySQL, register window classes, launch the main dashboard, and
 *            run the standard Win32 message loop.
 * ----------------------------------------------------------------------------
 */
int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE hPrevInstance,
    LPSTR lpCmdLine,
    int nCmdShow
) {
    (void)hPrevInstance;
    (void)lpCmdLine;

    const char *dbUser = getenv(ENV_DB_USER);
    const char *dbPassword = getenv(ENV_DB_PASSWORD);

    if (dbUser == NULL || dbPassword == NULL) {
        error(NULL, "Set database credentials in PowerShell first.");
        return 1;
    }

    connectDatabase(dbUser, dbPassword);
    if (conn == NULL || mysql_ping(conn)) {
        error(NULL, "MySQL connection failed.");
        return 1;
    }

    /* Register child form window class */
    WNDCLASSA wc;
    memset(&wc, 0, sizeof(wc));
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpfnWndProc = formProc;
    wc.lpszClassName = FORM_WINDOW_CLASS;

    if (!RegisterClassA(&wc)) {
        closeDatabase();
        return 1;
    }

    /* Register main dashboard window class */
    wc.lpfnWndProc = mainProc;
    wc.lpszClassName = MAIN_WINDOW_CLASS;

    if (!RegisterClassA(&wc)) {
        closeDatabase();
        return 1;
    }

    /* Create main application window */
    mainWindow = CreateWindowA(
        MAIN_WINDOW_CLASS,
        MAIN_WINDOW_TITLE,
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        MAIN_WIN_WIDTH,
        MAIN_WIN_HEIGHT,
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (mainWindow == NULL) {
        closeDatabase();
        return 1;
    }

    ShowWindow(mainWindow, nCmdShow);
    UpdateWindow(mainWindow);

    /* Standard Windows message loop with dialog tab support for forms */
    MSG msg;
    int result;
    while ((result = GetMessageA(&msg, NULL, 0, 0)) > 0) {
        if (form == NULL || !IsDialogMessageA(form, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

    closeDatabase();
    return (result < 0) ? 1 : (int)msg.wParam;
}