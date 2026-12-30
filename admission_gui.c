/*
 * ============================================================================
 * PROJECT     : ADVANCED HOSPITAL MANAGEMENT SYSTEM
 * TEAM        : GROUP 2 - HOSPITAL OPERATIONS
 * FILE        : admission_gui.c
 * MODULE      : ADMISSION & PATIENT REGISTRATION GUI
 * LANGUAGE    : C (Win32 API)
 * DATABASE    : MySQL 8.4
 * ============================================================================
 * DESCRIPTION :
 *     Provides a native Windows graphical user interface (GUI) for patient
 *     registration and administrative admission records using the existing
 *     database.h and database.c connection layer.
 *
 * KEY FEATURES :
 *     - View all registered patients
 *     - Register new patient (with hex-encoded SQL strings)
 *     - Admit patient (atomic transaction with row-level locking)
 *     - View all admissions, active admissions, and discharged patients
 *     - Search admission by ID
 *     - Allocate available bed to an active admission (atomic transaction)
 *     - Discharge patient (marks bed for Cleaning, updates history atomically)
 *     - View admission status history
 *
 * CONFIGURATION :
 *     Database credentials are supplied via environment variables:
 *         - HOSPITAL_DB_USER
 *         - HOSPITAL_DB_PASSWORD
 *
 * DISCLAIMER :
 *     Use fictional patient details for the college demonstration. Clinical
 *     and discharge decisions are made by authorized staff, not by the
 *     software. This is NOT a production hospital system.
 * ============================================================================
 */

/* ============================================================================
 * HEADER INCLUDES
 * ============================================================================ */

#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include "database.h"

/* ============================================================================
 * APPLICATION CONSTANTS & CONFIGURATION
 * ============================================================================ */

/* Window class names and titles */
#define DASHBOARD_WINDOW_CLASS    "AdmissionDashboard"
#define FORM_WINDOW_CLASS         "AdmissionEntryForm"
#define DASHBOARD_WINDOW_TITLE    "Hospital Management - Admission Management"
#define APP_DIALOG_TITLE          "Admission Management"

/* Main dashboard window dimensions */
#define DASHBOARD_WIN_WIDTH       1050
#define DASHBOARD_WIN_HEIGHT      690

/* Child form window dimensions and offset from dashboard */
#define FORM_WIN_OFFSET_X         25
#define FORM_WIN_OFFSET_Y         95
#define FORM_WIN_WIDTH            510
#define FORM_WIN_DEFAULT_HEIGHT   340
#define FORM_WIN_REGISTER_HEIGHT  425

/* Dashboard control layout dimensions */
#define DASHBOARD_MARGIN_X        20
#define DASHBOARD_HEADER_WIDTH    990
#define DASHBOARD_BUTTON_WIDTH    340
#define DASHBOARD_BUTTON_HEIGHT   39
#define DASHBOARD_BUTTON_START_Y  100
#define DASHBOARD_BUTTON_STEP_Y   47
#define DASHBOARD_BUTTON_COUNT    10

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
#define FORM_LABEL_WIDTH          155
#define FORM_LABEL_HEIGHT         25
#define FORM_INPUT_X              180
#define FORM_INPUT_WIDTH          290
#define FORM_EDIT_HEIGHT          28
#define FORM_COMBO_HEIGHT         130
#define FORM_BUTTON_DEFAULT_Y     235
#define FORM_BUTTON_REGISTER_Y    330
#define FORM_BUTTON_WIDTH         135
#define FORM_BUTTON_HEIGHT        36
#define FORM_SAVE_BUTTON_X        180
#define FORM_CANCEL_BUTTON_X      335

/* Buffer sizes and input limits */
#define NUM_BUFFER_SIZE           64
#define DOCTOR_TEXT_BUFFER_SIZE   16
#define MESSAGE_BUFFER_SIZE       128
#define PREV_STATUS_BUFFER_SIZE   40

#define PATIENT_NAME_BUF_SIZE     151
#define PATIENT_PHONE_BUF_SIZE    21
#define PATIENT_ADDR_BUF_SIZE     256
#define PATIENT_BLOOD_BUF_SIZE    11
#define PATIENT_CONTACT_BUF_SIZE  21
#define DIAGNOSIS_BUF_SIZE        256

#define PATIENT_NAME_HEX_SIZE     301
#define PATIENT_PHONE_HEX_SIZE    41
#define PATIENT_ADDR_HEX_SIZE     511
#define PATIENT_BLOOD_HEX_SIZE    21
#define PATIENT_CONTACT_HEX_SIZE  41
#define DIAGNOSIS_HEX_SIZE        511

#define SQL_SMALL_BUFFER_SIZE     1024
#define SQL_DISCHARGE_BUF_SIZE    1200
#define SQL_LARGE_BUFFER_SIZE     2048

#define MAX_ID_TEXT_LENGTH        10
#define MAX_AGE_TEXT_LENGTH       3
#define MAX_PATIENT_NAME_LEN      150
#define MAX_PHONE_LEN             20
#define MAX_ADDRESS_LEN           255
#define MAX_BLOOD_GROUP_LEN       10
#define MAX_DIAGNOSIS_LEN         255

#define MIN_PATIENT_AGE           0
#define MAX_PATIENT_AGE           130
#define MAX_FORM_FIELDS           8
#define GENDER_COUNT              3

/* Environment variable names */
#define ENV_DB_USER               "HOSPITAL_DB_USER"
#define ENV_DB_PASSWORD           "HOSPITAL_DB_PASSWORD"

/* Shared SELECT query for admissions including patient and active bed info */
#define ADMISSION_SELECT \
    "SELECT a.admission_id, p.patient_name, a.department_id, " \
    "a.doctor_id, a.admission_date, a.diagnosis, " \
    "a.admission_status, a.discharge_date, b.bed_id, b.bed_number " \
    "FROM admissions a JOIN patients p ON p.patient_id=a.patient_id " \
    "LEFT JOIN bed_allocations ba ON ba.admission_id=a.admission_id " \
    "AND ba.allocation_status='Active' " \
    "LEFT JOIN beds b ON b.bed_id=ba.bed_id "

/* ============================================================================
 * CONTROL IDENTIFIERS & OPERATION MODES
 * ============================================================================ */

enum Operations {
    ID_CONTROL_NONE     = 0,

    /* Dashboard button IDs */
    VIEW_PATIENTS       = 1,
    REGISTER_PATIENT    = 2,
    ADMIT_PATIENT       = 3,
    VIEW_ADMISSIONS     = 4,
    SEARCH_ADMISSION    = 5,
    ALLOCATE_BED        = 6,
    DISCHARGE_PATIENT   = 7,
    ACTIVE_ADMISSIONS   = 8,
    ADMISSION_HISTORY   = 9,
    DISCHARGED_PATIENTS = 10,
    EXIT_APPLICATION    = 11,

    /* Child form button IDs */
    SAVE_FORM           = 201,
    CANCEL_FORM         = 202
};

/* ============================================================================
 * GLOBAL MODULE STATE
 * ============================================================================ */

/* Window handles for the dashboard, output panel, and active child form */
static HWND dashboard = NULL;
static HWND output = NULL;
static HWND form = NULL;
static HWND fields[MAX_FORM_FIELDS] = { NULL };

/* Shared font handle applied to all native Win32 controls */
static HFONT font = NULL;

/* Identifies which database operation the currently open form performs */
static int mode = 0;

/* Predefined gender options for patient registration */
static const char *genders[GENDER_COUNT] = {
    "Male",
    "Female",
    "Other"
};

/* ============================================================================
 * FUNCTION PROTOTYPES
 * ============================================================================ */

/* GUI Utilities */
static HWND control(
    HWND parent,
    const char *className,
    const char *label,
    DWORD style,
    int x,
    int y,
    int width,
    int height,
    int id
);
static HWND editField(HWND parent, const char *label, int y, int limit);
static void errorBox(HWND owner, const char *message);
static void successBox(HWND owner, const char *message);
static void append(const char *value);
static void appendRecords(const char *title, const char *sql);
static void showRecords(const char *title, const char *sql);

/* Input Validation Helpers */
static int readNumber(HWND field, int minimum, int maximum, int *value);
static int readId(HWND field, int *id);
static void encodeField(HWND field, char *raw, int size, char *encoded);

/* Database Transaction & Helper Functions */
static int execute(HWND owner, const char *sql);
static int changeOne(HWND owner, const char *sql, const char *failure);
static int beginAdmissionTransaction(HWND owner);
static void rollbackAdmissionTransaction(HWND owner);
static int finishAdmissionTransaction(HWND owner);
static int requireRecord(HWND owner, const char *sql, const char *failure);
static int addHistory(
    HWND owner,
    unsigned long long id,
    const char *oldStatus,
    const char *newStatus,
    const char *remarks
);

/* Core Admission & Patient Operations */
static void viewPatients(void);
static int registerPatient(HWND owner);
static int admitPatient(HWND owner);
static void viewAdmissions(void);
static int searchAdmission(HWND owner);
static int allocateBed(HWND owner);
static int dischargePatient(HWND owner);
static void viewActiveAdmissions(void);
static void viewAdmissionHistory(void);
static void viewDischargedPatients(void);

/* Form Management & Window Procedures */
static void showFormReference(int operation);
static void openForm(int operation);
static LRESULT CALLBACK formProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
static LRESULT CALLBACK mainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

/* ============================================================================
 * GUI UTILITIES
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
    const char *label,
    DWORD style,
    int x,
    int y,
    int width,
    int height,
    int id
) {
    HWND child = CreateWindowA(
        className,
        label,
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
 * Purpose  : Display an error message box for application or database errors.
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
 * Function : successBox
 * Purpose  : Display an informational message box on successful operations.
 * ----------------------------------------------------------------------------
 */
static void successBox(HWND owner, const char *message) {
    MessageBoxA(
        owner,
        message != NULL ? message : "Operation completed.",
        APP_DIALOG_TITLE,
        MB_OK | MB_ICONINFORMATION
    );
}

/*
 * ----------------------------------------------------------------------------
 * Function : append
 * Purpose  : Append text to the end of the read-only results panel.
 * ----------------------------------------------------------------------------
 */
static void append(const char *value) {
    if (output == NULL || value == NULL) {
        return;
    }

    LRESULT end = GetWindowTextLengthA(output);
    SendMessageA(output, EM_SETSEL, end, end);
    SendMessageA(output, EM_REPLACESEL, FALSE, (LPARAM)value);
}

/*
 * ----------------------------------------------------------------------------
 * Function : appendRecords
 * Purpose  : Execute a SELECT query and append formatted results to the panel.
 * ----------------------------------------------------------------------------
 */
static void appendRecords(const char *title, const char *sql) {
    append(title);
    append("\r\n========================================\r\n");

    if (mysql_query(conn, sql)) {
        append(mysql_error(conn));
        append("\r\n");
        return;
    }

    MYSQL_RES *result = mysql_store_result(conn);
    if (result == NULL) {
        append(mysql_error(conn));
        append("\r\n");
        return;
    }

    MYSQL_FIELD *columns = mysql_fetch_fields(result);
    unsigned int count = mysql_num_fields(result);
    MYSQL_ROW row;

    if (mysql_num_rows(result) == 0) {
        append("No records found.\r\n");
    }

    while ((row = mysql_fetch_row(result)) != NULL) {
        for (unsigned int i = 0; i < count; ++i) {
            append(columns[i].name);
            append(": ");
            append(row[i] != NULL ? row[i] : "NULL");
            append("\r\n");
        }
        append("----------------------------------------\r\n");
    }

    mysql_free_result(result);
    append("\r\n");
}

/*
 * ----------------------------------------------------------------------------
 * Function : showRecords
 * Purpose  : Clear the output panel, render records, and scroll to the top.
 * ----------------------------------------------------------------------------
 */
static void showRecords(const char *title, const char *sql) {
    SetWindowTextA(output, "");
    appendRecords(title, sql);
    SendMessageA(output, EM_SETSEL, 0, 0);
    SendMessageA(output, EM_SCROLLCARET, 0, 0);
}

/*
 * ----------------------------------------------------------------------------
 * Function : editField
 * Purpose  : Create a labelled single-line text input with a length limit.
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

    HWND edit = control(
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

    SendMessageA(edit, EM_SETLIMITTEXT, (WPARAM)limit, 0);
    return edit;
}

/* ============================================================================
 * INPUT VALIDATION HELPERS
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : readNumber
 * Purpose  : Parse a bounded integer from an edit control and reject trailing
 *            invalid characters or range overflows.
 * ----------------------------------------------------------------------------
 */
static int readNumber(HWND field, int minimum, int maximum, int *value) {
    char input[NUM_BUFFER_SIZE];
    char *end = NULL;

    GetWindowTextA(field, input, sizeof(input));
    errno = 0;
    long number = strtol(input, &end, 10);

    if (errno == ERANGE ||
        end == input ||
        *end != '\0' ||
        number < minimum ||
        number > maximum) {
        return 0;
    }

    *value = (int)number;
    return 1;
}

/*
 * ----------------------------------------------------------------------------
 * Function : readId
 * Purpose  : Parse a strictly positive integer ID (1 to INT_MAX).
 * ----------------------------------------------------------------------------
 */
static int readId(HWND field, int *id) {
    return readNumber(field, 1, INT_MAX, id);
}

/*
 * ----------------------------------------------------------------------------
 * Function : encodeField
 * Purpose  : Read user text and encode it as a hexadecimal string before
 *            insertion into SQL (via UNHEX) to prevent syntax/quoting issues.
 * ----------------------------------------------------------------------------
 */
static void encodeField(HWND field, char *raw, int size, char *encoded) {
    GetWindowTextA(field, raw, size);
    mysql_hex_string(encoded, raw, (unsigned long)strlen(raw));
}

/* ============================================================================
 * DATABASE TRANSACTION & HELPER FUNCTIONS
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : execute
 * Purpose  : Run a SQL statement and report any MySQL error in a dialog.
 * ----------------------------------------------------------------------------
 */
static int execute(HWND owner, const char *sql) {
    if (mysql_query(conn, sql)) {
        errorBox(owner, mysql_error(conn));
        return 0;
    }
    return 1;
}

/*
 * ----------------------------------------------------------------------------
 * Function : changeOne
 * Purpose  : Execute a SQL modification query and require exactly 1 row to be
 *            affected.
 * ----------------------------------------------------------------------------
 */
static int changeOne(HWND owner, const char *sql, const char *failure) {
    if (!execute(owner, sql)) {
        return 0;
    }

    if (mysql_affected_rows(conn) != 1) {
        errorBox(owner, failure);
        return 0;
    }

    return 1;
}

/*
 * ----------------------------------------------------------------------------
 * Function : beginAdmissionTransaction
 * Purpose  : Start a MySQL transaction.
 * ----------------------------------------------------------------------------
 */
static int beginAdmissionTransaction(HWND owner) {
    return execute(owner, "START TRANSACTION");
}

/*
 * ----------------------------------------------------------------------------
 * Function : rollbackAdmissionTransaction
 * Purpose  : Roll back the current MySQL transaction.
 * ----------------------------------------------------------------------------
 */
static void rollbackAdmissionTransaction(HWND owner) {
    if (mysql_rollback(conn)) {
        errorBox(owner, "Rollback failed. Check the connection.");
    }
}

/*
 * ----------------------------------------------------------------------------
 * Function : finishAdmissionTransaction
 * Purpose  : Commit the current MySQL transaction; roll back if commit fails.
 * ----------------------------------------------------------------------------
 */
static int finishAdmissionTransaction(HWND owner) {
    if (mysql_commit(conn)) {
        errorBox(owner, mysql_error(conn));
        rollbackAdmissionTransaction(owner);
        return 0;
    }
    return 1;
}

/*
 * ----------------------------------------------------------------------------
 * Function : requireRecord
 * Purpose  : Execute a SELECT/FOR UPDATE query, confirm exactly one matching
 *            record exists, and release the result set immediately.
 * ----------------------------------------------------------------------------
 */
static int requireRecord(HWND owner, const char *sql, const char *failure) {
    if (!execute(owner, sql)) {
        return 0;
    }

    MYSQL_RES *result = mysql_store_result(conn);
    if (result == NULL) {
        errorBox(owner, mysql_error(conn));
        return 0;
    }

    int found = (mysql_num_rows(result) == 1);
    mysql_free_result(result);

    if (!found) {
        errorBox(owner, failure);
    }

    return found;
}

/*
 * ----------------------------------------------------------------------------
 * Function : addHistory
 * Purpose  : Store an administrative status change in admission_history.
 * ----------------------------------------------------------------------------
 */
static int addHistory(
    HWND owner,
    unsigned long long id,
    const char *oldStatus,
    const char *newStatus,
    const char *remarks
) {
    char sql[SQL_SMALL_BUFFER_SIZE];
    char previous[PREV_STATUS_BUFFER_SIZE];

    if (oldStatus != NULL) {
        snprintf(previous, sizeof(previous), "'%s'", oldStatus);
    } else {
        strcpy(previous, "NULL");
    }

    snprintf(
        sql,
        sizeof(sql),
        "INSERT INTO admission_history "
        "(admission_id, previous_status, new_status, remarks) "
        "VALUES (%llu, %s, '%s', '%s')",
        id,
        previous,
        newStatus,
        remarks
    );

    return changeOne(owner, sql, "Unable to save admission history.");
}

/* ============================================================================
 * 1. VIEW ALL PATIENTS
 * ============================================================================ */

static void viewPatients(void) {
    showRecords(
        "ALL REGISTERED PATIENTS",
        "SELECT * FROM patients ORDER BY patient_id"
    );
}

/* ============================================================================
 * 2. REGISTER NEW PATIENT
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : registerPatient
 * Purpose  : Validate patient registration form fields and insert a new
 *            patient record using hex-encoded text literals.
 * ----------------------------------------------------------------------------
 */
static int registerPatient(HWND owner) {
    char name[PATIENT_NAME_BUF_SIZE];
    char phone[PATIENT_PHONE_BUF_SIZE];
    char address[PATIENT_ADDR_BUF_SIZE];
    char blood[PATIENT_BLOOD_BUF_SIZE];
    char contact[PATIENT_CONTACT_BUF_SIZE];

    char nameHex[PATIENT_NAME_HEX_SIZE];
    char phoneHex[PATIENT_PHONE_HEX_SIZE];
    char addressHex[PATIENT_ADDR_HEX_SIZE];
    char bloodHex[PATIENT_BLOOD_HEX_SIZE];
    char contactHex[PATIENT_CONTACT_HEX_SIZE];

    char sql[SQL_LARGE_BUFFER_SIZE];
    int age = 0;

    encodeField(fields[0], name, sizeof(name), nameHex);
    encodeField(fields[3], phone, sizeof(phone), phoneHex);
    encodeField(fields[4], address, sizeof(address), addressHex);
    encodeField(fields[5], blood, sizeof(blood), bloodHex);
    encodeField(fields[6], contact, sizeof(contact), contactHex);

    LRESULT gender = SendMessageA(fields[2], CB_GETCURSEL, 0, 0);

    if (name[0] == '\0' ||
        !readNumber(fields[1], MIN_PATIENT_AGE, MAX_PATIENT_AGE, &age) ||
        gender < 0 ||
        gender >= GENDER_COUNT) {
        errorBox(owner, "Enter patient name, valid age (0-130) and gender.");
        return 0;
    }

    snprintf(
        sql,
        sizeof(sql),
        "INSERT INTO patients "
        "(patient_name, age, gender, phone, address, blood_group, emergency_contact) "
        "VALUES ("
        "UNHEX('%s'), %d, '%s', "
        "NULLIF(UNHEX('%s'), ''), NULLIF(UNHEX('%s'), ''), "
        "NULLIF(UNHEX('%s'), ''), NULLIF(UNHEX('%s'), ''))",
        nameHex,
        age,
        genders[gender],
        phoneHex,
        addressHex,
        bloodHex,
        contactHex
    );

    if (!changeOne(owner, sql, "Patient registration failed.")) {
        return 0;
    }

    snprintf(
        sql,
        sizeof(sql),
        "Patient registered. Patient ID: %llu",
        (unsigned long long)mysql_insert_id(conn)
    );

    successBox(owner, sql);
    viewPatients();
    return 1;
}

/* ============================================================================
 * 3. ADMIT PATIENT
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : admitPatient
 * Purpose  : Create an admission for an existing patient and department in an
 *            atomic transaction. If a doctor ID is provided, verifies that
 *            the doctor belongs to the selected department.
 * ----------------------------------------------------------------------------
 */
static int admitPatient(HWND owner) {
    int patientId = 0;
    int departmentId = 0;
    int doctorId = 0;

    char description[DIAGNOSIS_BUF_SIZE];
    char descriptionHex[DIAGNOSIS_HEX_SIZE];
    char doctorText[DOCTOR_TEXT_BUFFER_SIZE];
    char sql[SQL_LARGE_BUFFER_SIZE];
    char message[MESSAGE_BUFFER_SIZE];

    if (!readId(fields[0], &patientId) || !readId(fields[1], &departmentId)) {
        errorBox(owner, "Enter valid patient and department IDs.");
        return 0;
    }

    GetWindowTextA(fields[2], doctorText, sizeof(doctorText));

    if (doctorText[0] != '\0') {
        if (!readId(fields[2], &doctorId)) {
            errorBox(owner, "Doctor ID must be positive or left blank.");
            return 0;
        }
    } else {
        doctorId = 0;
        strcpy(doctorText, "NULL");
    }

    encodeField(fields[3], description, sizeof(description), descriptionHex);

    if (!beginAdmissionTransaction(owner)) {
        return 0;
    }

    /* Lock patient row */
    snprintf(
        sql,
        sizeof(sql),
        "SELECT patient_id FROM patients WHERE patient_id=%d FOR UPDATE",
        patientId
    );
    if (!requireRecord(owner, sql, "Patient ID not found.")) {
        goto failure;
    }

    /* Lock department row */
    snprintf(
        sql,
        sizeof(sql),
        "SELECT department_id FROM departments "
        "WHERE department_id=%d FOR UPDATE",
        departmentId
    );
    if (!requireRecord(owner, sql, "Department ID not found.")) {
        goto failure;
    }

    /* Lock and verify optional doctor belongs to the selected department */
    if (doctorId != 0) {
        snprintf(doctorText, sizeof(doctorText), "%d", doctorId);
        snprintf(
            sql,
            sizeof(sql),
            "SELECT doctor_id FROM doctors "
            "WHERE doctor_id=%d AND department_id=%d FOR UPDATE",
            doctorId,
            departmentId
        );
        if (!requireRecord(owner, sql, "Doctor not found in this department.")) {
            goto failure;
        }
    }

    /* Insert admission if patient does not already have an active admission */
    snprintf(
        sql,
        sizeof(sql),
        "INSERT INTO admissions "
        "(patient_id, department_id, doctor_id, diagnosis, admission_status) "
        "SELECT %d, %d, %s, UNHEX('%s'), 'Admitted' "
        "WHERE NOT EXISTS ("
        "SELECT 1 FROM admissions "
        "WHERE patient_id=%d AND admission_status='Admitted')",
        patientId,
        departmentId,
        doctorText,
        descriptionHex,
        patientId
    );
    if (!changeOne(owner, sql, "Patient already has an active admission.")) {
        goto failure;
    }

    unsigned long long admissionId = (unsigned long long)mysql_insert_id(conn);

    if (!addHistory(owner, admissionId, NULL, "Admitted", "Admission registered")) {
        goto failure;
    }

    if (!finishAdmissionTransaction(owner)) {
        return 0;
    }

    snprintf(
        message,
        sizeof(message),
        "Admission created. Admission ID: %llu",
        admissionId
    );
    successBox(owner, message);

    showRecords(
        "ACTIVE ADMISSIONS",
        ADMISSION_SELECT "WHERE a.admission_status='Admitted' ORDER BY a.admission_id"
    );
    return 1;

failure:
    rollbackAdmissionTransaction(owner);
    return 0;
}

/* ============================================================================
 * 4. VIEW ALL ADMISSIONS
 * ============================================================================ */

static void viewAdmissions(void) {
    showRecords(
        "ALL ADMISSIONS",
        ADMISSION_SELECT "ORDER BY a.admission_id DESC"
    );
}

/* ============================================================================
 * 5. SEARCH ADMISSION
 * ============================================================================ */

static int searchAdmission(HWND owner) {
    int id = 0;
    char sql[SQL_SMALL_BUFFER_SIZE];

    if (!readId(fields[0], &id)) {
        errorBox(owner, "Enter a valid admission ID.");
        return 0;
    }

    snprintf(sql, sizeof(sql), ADMISSION_SELECT "WHERE a.admission_id=%d", id);
    showRecords("ADMISSION DETAILS", sql);
    return 1;
}

/* ============================================================================
 * 6. BED ALLOCATION
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : allocateBed
 * Purpose  : Atomically lock the admission and bed rows, verify the bed is
 *            available and in the same department, create the allocation, mark
 *            the bed Occupied, and record admission history.
 * ----------------------------------------------------------------------------
 */
static int allocateBed(HWND owner) {
    int admissionId = 0;
    int bedId = 0;
    char sql[SQL_SMALL_BUFFER_SIZE];

    if (!readId(fields[0], &admissionId) || !readId(fields[1], &bedId)) {
        errorBox(owner, "Enter valid admission and bed IDs.");
        return 0;
    }

    if (!beginAdmissionTransaction(owner)) {
        return 0;
    }

    /* Lock active admission row */
    snprintf(
        sql,
        sizeof(sql),
        "SELECT admission_id FROM admissions "
        "WHERE admission_id=%d AND admission_status='Admitted' FOR UPDATE",
        admissionId
    );
    if (!requireRecord(owner, sql, "Active admission not found.")) {
        goto failure;
    }

    /* Lock available bed in the same department */
    snprintf(
        sql,
        sizeof(sql),
        "SELECT b.bed_id FROM beds b "
        "JOIN rooms r ON r.room_id=b.room_id "
        "JOIN admissions a ON a.department_id=r.department_id "
        "WHERE b.bed_id=%d AND a.admission_id=%d "
        "AND b.bed_status='Available' "
        "AND r.room_status IN ('Available','Occupied') FOR UPDATE",
        bedId,
        admissionId
    );
    if (!requireRecord(owner, sql, "Bed unavailable or in a different department.")) {
        goto failure;
    }

    /* Create active allocation record */
    snprintf(
        sql,
        sizeof(sql),
        "INSERT INTO bed_allocations (admission_id, bed_id, allocation_status) "
        "SELECT %d, %d, 'Active' WHERE NOT EXISTS ("
        "SELECT 1 FROM bed_allocations WHERE allocation_status='Active' "
        "AND (admission_id=%d OR bed_id=%d))",
        admissionId,
        bedId,
        admissionId,
        bedId
    );
    if (!changeOne(owner, sql, "Admission or bed already has an active allocation.")) {
        goto failure;
    }

    /* Mark bed as Occupied */
    snprintf(
        sql,
        sizeof(sql),
        "UPDATE beds SET bed_status='Occupied' "
        "WHERE bed_id=%d AND bed_status='Available'",
        bedId
    );
    if (!changeOne(owner, sql, "Bed status update failed.")) {
        goto failure;
    }

    /* Record allocation timestamp */
    snprintf(
        sql,
        sizeof(sql),
        "UPDATE admissions SET allocated_time=NOW() WHERE admission_id=%d",
        admissionId
    );
    if (!execute(owner, sql)) {
        goto failure;
    }

    if (!addHistory(
            owner,
            (unsigned long long)admissionId,
            "Admitted",
            "Admitted",
            "Bed allocated"
        )) {
        goto failure;
    }

    if (!finishAdmissionTransaction(owner)) {
        return 0;
    }

    successBox(owner, "Bed allocated successfully.");
    viewAdmissions();
    return 1;

failure:
    rollbackAdmissionTransaction(owner);
    return 0;
}

/* ============================================================================
 * 7. DISCHARGE PATIENT
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : dischargePatient
 * Purpose  : Record an authorized administrative discharge. Marks any active
 *            assigned bed for 'Cleaning', releases the bed allocation, sets
 *            admission_status to 'Discharged', and logs admission history.
 * ----------------------------------------------------------------------------
 */
static int dischargePatient(HWND owner) {
    int admissionId = 0;
    char sql[SQL_DISCHARGE_BUF_SIZE];

    if (!readId(fields[0], &admissionId)) {
        errorBox(owner, "Enter a valid admission ID.");
        return 0;
    }

    if (MessageBoxA(
            owner,
            "Demo only: confirm staff authorization and clearance have been recorded.",
            "Confirm administrative discharge",
            MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2
        ) != IDYES) {
        return 0;
    }

    if (!beginAdmissionTransaction(owner)) {
        return 0;
    }

    /* Lock active admission row */
    snprintf(
        sql,
        sizeof(sql),
        "SELECT admission_id FROM admissions "
        "WHERE admission_id=%d AND admission_status='Admitted' FOR UPDATE",
        admissionId
    );
    if (!requireRecord(owner, sql, "Active admission not found.")) {
        goto failure;
    }

    /* Mark any actively assigned bed for cleaning */
    snprintf(
        sql,
        sizeof(sql),
        "UPDATE beds b "
        "JOIN bed_allocations ba ON ba.bed_id=b.bed_id "
        "SET b.bed_status='Cleaning' "
        "WHERE ba.admission_id=%d AND ba.allocation_status='Active'",
        admissionId
    );
    if (!execute(owner, sql)) {
        goto failure;
    }

    /* Release the active bed allocation */
    snprintf(
        sql,
        sizeof(sql),
        "UPDATE bed_allocations "
        "SET allocation_status='Released', released_at=NOW() "
        "WHERE admission_id=%d AND allocation_status='Active'",
        admissionId
    );
    if (!execute(owner, sql)) {
        goto failure;
    }

    /* Mark admission as Discharged */
    snprintf(
        sql,
        sizeof(sql),
        "UPDATE admissions "
        "SET admission_status='Discharged', discharge_date=NOW() "
        "WHERE admission_id=%d AND admission_status='Admitted'",
        admissionId
    );
    if (!changeOne(owner, sql, "Discharge could not be recorded.")) {
        goto failure;
    }

    if (!addHistory(
            owner,
            (unsigned long long)admissionId,
            "Admitted",
            "Discharged",
            "Administrative discharge recorded"
        )) {
        goto failure;
    }

    if (!finishAdmissionTransaction(owner)) {
        return 0;
    }

    successBox(owner, "Discharge recorded. Assigned bed marked for cleaning.");
    viewAdmissions();
    return 1;

failure:
    rollbackAdmissionTransaction(owner);
    return 0;
}

/* ============================================================================
 * 8-10. REPORTS & LISTINGS
 * ============================================================================ */

static void viewActiveAdmissions(void) {
    showRecords(
        "ACTIVE ADMISSIONS",
        ADMISSION_SELECT "WHERE a.admission_status='Admitted' ORDER BY a.admission_id"
    );
}

static void viewAdmissionHistory(void) {
    showRecords(
        "ADMISSION HISTORY",
        "SELECT * FROM admission_history ORDER BY updated_at DESC"
    );
}

static void viewDischargedPatients(void) {
    showRecords(
        "DISCHARGED PATIENTS",
        ADMISSION_SELECT
        "WHERE a.admission_status='Discharged' ORDER BY a.discharge_date DESC"
    );
}

/* ============================================================================
 * FORM MANAGEMENT & CHILD WINDOW PROCEDURE
 * ============================================================================ */

/*
 * ----------------------------------------------------------------------------
 * Function : showFormReference
 * Purpose  : Display supporting reference IDs in the dashboard output panel
 *            before opening a data-entry form.
 * ----------------------------------------------------------------------------
 */
static void showFormReference(int operation) {
    if (operation == ADMIT_PATIENT) {
        showRecords(
            "PATIENT IDS",
            "SELECT patient_id, patient_name FROM patients"
        );
        appendRecords(
            "DEPARTMENTS",
            "SELECT department_id, department_name FROM departments"
        );
        appendRecords(
            "DOCTORS",
            "SELECT doctor_id, doctor_name, department_id FROM doctors"
        );
    } else if (operation == ALLOCATE_BED) {
        viewActiveAdmissions();
        appendRecords(
            "AVAILABLE BEDS",
            "SELECT b.bed_id, b.bed_number, r.department_id, r.room_number "
            "FROM beds b JOIN rooms r ON r.room_id=b.room_id "
            "WHERE b.bed_status='Available' "
            "AND r.room_status IN ('Available','Occupied')"
        );
    } else if (operation == DISCHARGE_PATIENT) {
        viewActiveAdmissions();
    }

    SendMessageA(output, EM_SETSEL, 0, 0);
    SendMessageA(output, EM_SCROLLCARET, 0, 0);
}

/*
 * ----------------------------------------------------------------------------
 * Function : formProc
 * Purpose  : Handles child form Save, Search, and Cancel commands and restores
 *            focus to the dashboard upon closing.
 * ----------------------------------------------------------------------------
 */
static LRESULT CALLBACK formProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_COMMAND: {
            int controlId = LOWORD(wp);

            if (controlId == SAVE_FORM) {
                int saved = 0;

                switch (mode) {
                    case REGISTER_PATIENT:  saved = registerPatient(hwnd);  break;
                    case ADMIT_PATIENT:     saved = admitPatient(hwnd);     break;
                    case SEARCH_ADMISSION:  saved = searchAdmission(hwnd);  break;
                    case ALLOCATE_BED:      saved = allocateBed(hwnd);      break;
                    case DISCHARGE_PATIENT: saved = dischargePatient(hwnd); break;
                }

                if (saved) {
                    DestroyWindow(hwnd);
                }
                return 0;
            }

            if (controlId == CANCEL_FORM) {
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
 * Purpose  : Build and display the modal-like entry form corresponding to the
 *            selected admission or patient operation.
 * ----------------------------------------------------------------------------
 */
static void openForm(int operation) {
    const char *title = APP_DIALOG_TITLE;
    int buttonY = FORM_BUTTON_DEFAULT_Y;
    int height = FORM_WIN_DEFAULT_HEIGHT;

    mode = operation;
    memset(fields, 0, sizeof(fields));

    switch (operation) {
        case REGISTER_PATIENT:
            title = "Register New Patient";
            buttonY = FORM_BUTTON_REGISTER_Y;
            height = FORM_WIN_REGISTER_HEIGHT;
            break;
        case ADMIT_PATIENT:
            title = "Admit Patient";
            break;
        case SEARCH_ADMISSION:
            title = "Search Admission";
            break;
        case ALLOCATE_BED:
            title = "Allocate Bed";
            break;
        case DISCHARGE_PATIENT:
            title = "Discharge Patient";
            break;
    }

    showFormReference(operation);

    RECT rect;
    GetWindowRect(dashboard, &rect);

    form = CreateWindowExA(
        WS_EX_DLGMODALFRAME,
        FORM_WINDOW_CLASS,
        title,
        WS_CAPTION | WS_SYSMENU,
        rect.left + FORM_WIN_OFFSET_X,
        rect.top + FORM_WIN_OFFSET_Y,
        FORM_WIN_WIDTH,
        height,
        dashboard,
        NULL,
        GetModuleHandleA(NULL),
        NULL
    );

    if (form == NULL) {
        errorBox(dashboard, "Unable to open entry form.");
        return;
    }

    if (operation == REGISTER_PATIENT) {
        fields[0] = editField(form, "Patient Name", 20, MAX_PATIENT_NAME_LEN);
        fields[1] = editField(form, "Age", 60, MAX_AGE_TEXT_LENGTH);

        control(
            form,
            "STATIC",
            "Gender",
            0,
            FORM_LABEL_X,
            104,
            FORM_LABEL_WIDTH,
            FORM_LABEL_HEIGHT,
            ID_CONTROL_NONE
        );

        fields[2] = control(
            form,
            "COMBOBOX",
            "",
            CBS_DROPDOWNLIST | WS_TABSTOP,
            FORM_INPUT_X,
            100,
            FORM_INPUT_WIDTH,
            FORM_COMBO_HEIGHT,
            ID_CONTROL_NONE
        );

        for (int i = 0; i < GENDER_COUNT; ++i) {
            SendMessageA(fields[2], CB_ADDSTRING, 0, (LPARAM)genders[i]);
        }
        SendMessageA(fields[2], CB_SETCURSEL, 0, 0);

        fields[3] = editField(form, "Phone (optional)", 140, MAX_PHONE_LEN);
        fields[4] = editField(form, "Address (optional)", 180, MAX_ADDRESS_LEN);
        fields[5] = editField(form, "Blood Group (optional)", 220, MAX_BLOOD_GROUP_LEN);
        fields[6] = editField(form, "Emergency Contact", 260, MAX_PHONE_LEN);
    } else if (operation == ADMIT_PATIENT) {
        fields[0] = editField(form, "Patient ID", 20, MAX_ID_TEXT_LENGTH);
        fields[1] = editField(form, "Department ID", 60, MAX_ID_TEXT_LENGTH);
        fields[2] = editField(form, "Doctor ID (optional)", 100, MAX_ID_TEXT_LENGTH);
        fields[3] = editField(form, "Recorded Diagnosis", 140, MAX_DIAGNOSIS_LEN);
    } else {
        fields[0] = editField(form, "Admission ID", 20, MAX_ID_TEXT_LENGTH);

        if (operation == ALLOCATE_BED) {
            fields[1] = editField(form, "Bed ID", 60, MAX_ID_TEXT_LENGTH);
        }
    }

    const char *submitText = (operation == SEARCH_ADMISSION) ? "Search" : "Save";

    control(
        form,
        "BUTTON",
        submitText,
        BS_DEFPUSHBUTTON | WS_TABSTOP,
        FORM_SAVE_BUTTON_X,
        buttonY,
        FORM_BUTTON_WIDTH,
        FORM_BUTTON_HEIGHT,
        SAVE_FORM
    );

    control(
        form,
        "BUTTON",
        "Cancel",
        WS_TABSTOP,
        FORM_CANCEL_BUTTON_X,
        buttonY,
        FORM_BUTTON_WIDTH,
        FORM_BUTTON_HEIGHT,
        CANCEL_FORM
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
 * Purpose  : Dispatch dashboard button clicks to their corresponding database
 *            operations and entry forms.
 * ----------------------------------------------------------------------------
 */
static LRESULT CALLBACK mainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_COMMAND: {
            switch (LOWORD(wp)) {
                case VIEW_PATIENTS:       viewPatients();               break;
                case REGISTER_PATIENT:    openForm(REGISTER_PATIENT);   break;
                case ADMIT_PATIENT:       openForm(ADMIT_PATIENT);      break;
                case VIEW_ADMISSIONS:     viewAdmissions();             break;
                case SEARCH_ADMISSION:    openForm(SEARCH_ADMISSION);   break;
                case ALLOCATE_BED:        openForm(ALLOCATE_BED);       break;
                case DISCHARGE_PATIENT:   openForm(DISCHARGE_PATIENT);  break;
                case ACTIVE_ADMISSIONS:   viewActiveAdmissions();       break;
                case ADMISSION_HISTORY:   viewAdmissionHistory();       break;
                case DISCHARGED_PATIENTS: viewDischargedPatients();     break;
                case EXIT_APPLICATION:    DestroyWindow(hwnd);          break;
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
        "View All Patients",
        "Register New Patient",
        "Admit Patient",
        "View All Admissions",
        "Search Admission",
        "Allocate Bed",
        "Discharge Patient",
        "View Active Admissions",
        "View Admission History",
        "View Discharged Patients"
    };

    const char *user = getenv(ENV_DB_USER);
    const char *password = getenv(ENV_DB_PASSWORD);

    /* Existing connection layer: no hardcoded database password */
    if (user == NULL || password == NULL) {
        errorBox(NULL, "Set HOSPITAL_DB_USER and HOSPITAL_DB_PASSWORD first.");
        return 1;
    }

    connectDatabase(user, password);

    if (conn == NULL || mysql_ping(conn)) {
        errorBox(NULL, "MySQL connection failed.");
        if (conn != NULL) {
            closeDatabase();
        }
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
        errorBox(NULL, "Window class registration failed.");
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
        "MySQL Status: CONNECTED | Admission Management (Demo)",
        0,
        DASHBOARD_MARGIN_X,
        55,
        DASHBOARD_HEADER_WIDTH,
        25,
        ID_CONTROL_NONE
    );

    /* Build dashboard action buttons */
    for (int i = 0; i < DASHBOARD_BUTTON_COUNT; ++i) {
        control(
            dashboard,
            "BUTTON",
            buttons[i],
            WS_TABSTOP,
            DASHBOARD_MARGIN_X,
            DASHBOARD_BUTTON_START_Y + (i * DASHBOARD_BUTTON_STEP_Y),
            DASHBOARD_BUTTON_WIDTH,
            DASHBOARD_BUTTON_HEIGHT,
            i + 1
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
        EXIT_APPLICATION
    );

    ShowWindow(dashboard, show);
    UpdateWindow(dashboard);

    /* Initial load of all admissions */
    viewAdmissions();

    /* Standard Windows message loop with dialog tab support for forms */
    MSG msg;
    int result;
    while ((result = GetMessageA(&msg, NULL, 0, 0)) > 0) {
        if (form != NULL && IsDialogMessageA(form, &msg)) {
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    closeDatabase();
    return (result == -1) ? 1 : 0;
}

/*
 * ============================================================================
 * END OF ADMISSION MANAGEMENT GUI
 * ============================================================================
 */