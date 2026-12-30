/*
 * =====================================================
 * PROJECT  : ADVANCED HOSPITAL MANAGEMENT SYSTEM
 * TEAM     : GROUP 2
 * FILE     : admission_management.c
 * DATABASE : MySQL Server 8.4
 * =====================================================
 *
 * This module manages patient registration, admission,
 * bed allocation, discharge and admission history.
 *
 * SQL transactions maintain database consistency
 * during operations involving multiple tables.
 * =====================================================
 */

#include <stdio.h>
#include <string.h>
#include "database.h"


/* ============= COMMON DATABASE FUNCTIONS ========= */

// Retrieve and display database records.

static void showAdmissionRecords(const char *query)
{
    MYSQL_RES *result = fetchRecords(query);

    if (result == NULL)
    {
        printf("Unable to fetch records.\n");
        return;
    }

    displayRecords(result);
}


// Execute an SQL statement and report errors.

static int runAdmissionQuery(const char *query)
{
    if (mysql_query(conn, query) != 0)
    {
        printf("Database Error: %s\n", mysql_error(conn));
        return 0;
    }

    return 1;
}


// Execute a statement that must modify one record.

static int changeOneRecord(const char *query)
{
    if (!runAdmissionQuery(query))
        return 0;

    if (mysql_affected_rows(conn) != 1)
    {
        printf("Record unavailable or invalid operation.\n");
        return 0;
    }

    return 1;
}


// Roll back an incomplete database transaction.

static void rollbackAdmission(void)
{
    if (mysql_rollback(conn) == 0)
        printf("Transaction Rolled Back.\n");
    else
        printf("Rollback failed: %s\n", mysql_error(conn));
}


/* ============= 1. VIEW ALL PATIENTS ============== */

// Display all registered patient records.

void viewPatients(void)
{
    printf("\n===== ALL PATIENTS =====\n");

    showAdmissionRecords("SELECT * FROM patients");
}


/* ============= 2. REGISTER NEW PATIENT =========== */

/*
 * Register a patient using basic personal information.
 * Prepared statements safely handle string inputs.
 */

void registerPatient(void)
{
    char name[151];
    char gender[10];
    char bloodGroup[11];
    char phone[21];

    int age;

    printf("\n===== REGISTER NEW PATIENT =====\n");

    printf("Enter Patient Name: ");

    if (scanf(" %150[^\n]", name) != 1)
        return;

    printf("Enter Age: ");

    if (scanf("%d", &age) != 1 ||
        age < 0 || age > 130)
    {
        printf("Invalid Age.\n");
        return;
    }

    printf("Enter Gender (Male/Female/Other): ");

    if (scanf("%9s", gender) != 1)
        return;

    if (strcmp(gender, "Male") != 0 &&
        strcmp(gender, "Female") != 0 &&
        strcmp(gender, "Other") != 0)
    {
        printf("Invalid Gender.\n");
        return;
    }

    printf("Enter Blood Group: ");

    if (scanf("%10s", bloodGroup) != 1)
        return;

    printf("Enter Phone Number: ");

    if (scanf("%20s", phone) != 1)
        return;


    /* Prepare patient insertion query */

    MYSQL_STMT *stmt = mysql_stmt_init(conn);

    if (stmt == NULL)
    {
        printf("Statement initialization failed.\n");
        return;
    }

    const char *query =
        "INSERT INTO patients "
        "(patient_name, age, gender, blood_group, phone) "
        "VALUES (?, ?, ?, ?, ?)";

    if (mysql_stmt_prepare(stmt, query,
                           strlen(query)) != 0)
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));

        mysql_stmt_close(stmt);
        return;
    }


    /* Bind patient information */

    MYSQL_BIND bind[5] = {0};

    bind[0].buffer_type = MYSQL_TYPE_STRING;
    bind[0].buffer = name;
    bind[0].buffer_length = strlen(name);

    bind[1].buffer_type = MYSQL_TYPE_LONG;
    bind[1].buffer = &age;

    bind[2].buffer_type = MYSQL_TYPE_STRING;
    bind[2].buffer = gender;
    bind[2].buffer_length = strlen(gender);

    bind[3].buffer_type = MYSQL_TYPE_STRING;
    bind[3].buffer = bloodGroup;
    bind[3].buffer_length = strlen(bloodGroup);

    bind[4].buffer_type = MYSQL_TYPE_STRING;
    bind[4].buffer = phone;
    bind[4].buffer_length = strlen(phone);


    /* Execute patient registration */

    if (mysql_stmt_bind_param(stmt, bind) == 0 &&
        mysql_stmt_execute(stmt) == 0)
    {
        printf("Patient Registered Successfully!\n");

        printf("Patient ID: %llu\n",
               (unsigned long long)
               mysql_stmt_insert_id(stmt));
    }
    else
    {
        printf("Error: %s\n", mysql_stmt_error(stmt));
    }

    mysql_stmt_close(stmt);
}


/* ============= 3. ADMIT PATIENT ================== */

/*
 * Create an admission for an existing patient.
 * The doctor must belong to the selected department.
 */

void admitPatient(void)
{
    int patientId;
    int departmentId;
    int doctorId;

    char query[1024];

    printf("\n===== ADMIT PATIENT =====\n");

    showAdmissionRecords(
        "SELECT patient_id, patient_name FROM patients"
    );

    printf("Enter Patient ID: ");

    if (scanf("%d", &patientId) != 1 || patientId <= 0)
        return;

    showAdmissionRecords("SELECT * FROM departments");

    printf("Enter Department ID: ");

    if (scanf("%d", &departmentId) != 1 ||
        departmentId <= 0)
        return;

    snprintf(query, sizeof(query),
             "SELECT * FROM doctors "
             "WHERE department_id = %d",
             departmentId);

    showAdmissionRecords(query);

    printf("Enter Doctor ID: ");

    if (scanf("%d", &doctorId) != 1 || doctorId <= 0)
        return;


    /* Begin admission transaction */

    if (!runAdmissionQuery("START TRANSACTION"))
        return;

    snprintf(query, sizeof(query),
             "INSERT INTO admissions "
             "(patient_id, department_id, doctor_id) "
             "SELECT p.patient_id, d.department_id, "
             "d.doctor_id FROM patients p "
             "JOIN doctors d ON d.doctor_id = %d "
             "WHERE p.patient_id = %d "
             "AND d.department_id = %d",
             doctorId, patientId, departmentId);

    if (!changeOneRecord(query))
    {
        rollbackAdmission();
        return;
    }

    unsigned long long admissionId =
        (unsigned long long)mysql_insert_id(conn);


    /* Record admission history */

    snprintf(query, sizeof(query),
             "INSERT INTO admission_history "
             "(admission_id, previous_status, "
             "new_status, remarks) "
             "VALUES (%llu, NULL, 'Admitted', "
             "'New patient admission')",
             admissionId);

    if (!changeOneRecord(query))
    {
        rollbackAdmission();
        return;
    }

    if (mysql_commit(conn) != 0)
    {
        rollbackAdmission();
        return;
    }

    printf("Patient Admitted Successfully!\n");
    printf("Admission ID: %llu\n", admissionId);
}


/* ============= 4. VIEW ALL ADMISSIONS ============= */

void viewAdmissions(void)
{
    printf("\n===== ALL ADMISSIONS =====\n");

    showAdmissionRecords("SELECT * FROM admissions");
}


/* ============= 5. SEARCH ADMISSION ================ */

// Search admission records using a unique admission ID.

void searchAdmission(void)
{
    int admissionId;
    char query[256];

    printf("Enter Admission ID: ");

    if (scanf("%d", &admissionId) != 1 ||
        admissionId <= 0)
        return;

    snprintf(query, sizeof(query),
             "SELECT * FROM admissions "
             "WHERE admission_id = %d",
             admissionId);

    showAdmissionRecords(query);
}


/* ============= 6. ALLOCATE BED =================== */

/*
 * Allocate an available bed to an active admission.
 * Update admission, bed and allocation records
 * within a single database transaction.
 */

void allocateBed(void)
{
    int admissionId;
    int bedId;

    char query[1024];

    printf("\n===== ALLOCATE BED =====\n");

    showAdmissionRecords(
        "SELECT * FROM admissions "
        "WHERE admission_status = 'Admitted'"
    );

    printf("Enter Admission ID: ");

    if (scanf("%d", &admissionId) != 1 ||
        admissionId <= 0)
        return;

    showAdmissionRecords(
        "SELECT b.* FROM beds b "
        "JOIN rooms r ON b.room_id = r.room_id "
        "WHERE b.bed_status = 'Available' "
        "AND r.room_status IN ('Available','Occupied')"
    );

    printf("Enter Bed ID: ");

    if (scanf("%d", &bedId) != 1 || bedId <= 0)
        return;


    /* Start allocation transaction */

    if (!runAdmissionQuery("START TRANSACTION"))
        return;


    /* Validate and update the active admission */

    snprintf(query, sizeof(query),
             "UPDATE admissions "
             "SET allocated_time = NOW() "
             "WHERE admission_id = %d "
             "AND admission_status = 'Admitted' "
             "AND allocated_time IS NULL",
             admissionId);

    if (!changeOneRecord(query))
        goto allocationFailed;


    /* Mark the selected bed as Occupied */

    snprintf(query, sizeof(query),
             "UPDATE beds b "
             "JOIN rooms r ON b.room_id = r.room_id "
             "JOIN admissions a "
             "ON a.admission_id = %d "
             "SET b.bed_status = 'Occupied' "
             "WHERE b.bed_id = %d "
             "AND b.bed_status = 'Available' "
             "AND r.department_id = a.department_id "
             "AND r.room_status IN "
             "('Available','Occupied')",
             admissionId, bedId);

    if (!changeOneRecord(query))
        goto allocationFailed;


    /* Insert active allocation record */

    snprintf(query, sizeof(query),
             "INSERT INTO bed_allocations "
             "(admission_id, bed_id, allocation_status) "
             "VALUES (%d, %d, 'Active')",
             admissionId, bedId);

    if (!changeOneRecord(query))
        goto allocationFailed;


    /* Save all database changes */

    if (mysql_commit(conn) != 0)
        goto allocationFailed;

    printf("Bed Allocated Successfully!\n");
    return;

allocationFailed:

    rollbackAdmission();
}


/* ============= 7. DISCHARGE PATIENT ============== */

/*
 * Record patient discharge, release the allocated bed
 * and mark it for cleaning.
 */

void dischargePatient(void)
{
    int admissionId;
    char query[1024];

    printf("\n===== DISCHARGE PATIENT =====\n");

    printf("Enter Admission ID: ");

    if (scanf("%d", &admissionId) != 1 ||
        admissionId <= 0)
        return;


    /* Start discharge transaction */

    if (!runAdmissionQuery("START TRANSACTION"))
        return;


    /* Update active admission status */

    snprintf(query, sizeof(query),
             "UPDATE admissions "
             "SET admission_status = 'Discharged', "
             "discharge_date = NOW() "
             "WHERE admission_id = %d "
             "AND admission_status = 'Admitted'",
             admissionId);

    if (!changeOneRecord(query))
        goto dischargeFailed;


    /* Mark allocated bed for cleaning */

    snprintf(query, sizeof(query),
             "UPDATE beds b "
             "JOIN bed_allocations ba "
             "ON b.bed_id = ba.bed_id "
             "SET b.bed_status = 'Cleaning' "
             "WHERE ba.admission_id = %d "
             "AND ba.allocation_status = 'Active'",
             admissionId);

    if (!runAdmissionQuery(query))
        goto dischargeFailed;


    /* Release active bed allocation */

    snprintf(query, sizeof(query),
             "UPDATE bed_allocations "
             "SET allocation_status = 'Released', "
             "released_at = NOW() "
             "WHERE admission_id = %d "
             "AND allocation_status = 'Active'",
             admissionId);

    if (!runAdmissionQuery(query))
        goto dischargeFailed;


    /* Store discharge history */

    snprintf(query, sizeof(query),
             "INSERT INTO admission_history "
             "(admission_id, previous_status, "
             "new_status, remarks) "
             "VALUES (%d, 'Admitted', 'Discharged', "
             "'Patient discharged')",
             admissionId);

    if (!changeOneRecord(query))
        goto dischargeFailed;

    if (mysql_commit(conn) != 0)
        goto dischargeFailed;

    printf("Patient Discharged Successfully!\n");
    return;

dischargeFailed:

    rollbackAdmission();
}


/* ============= 8. VIEW ACTIVE ADMISSIONS ========== */

void viewActiveAdmissions(void)
{
    printf("\n===== ACTIVE ADMISSIONS =====\n");

    showAdmissionRecords(
        "SELECT * FROM admissions "
        "WHERE admission_status = 'Admitted'"
    );
}


/* ============= 9. VIEW ADMISSION HISTORY ========== */

void viewAdmissionHistory(void)
{
    printf("\n===== ADMISSION HISTORY =====\n");

    showAdmissionRecords(
        "SELECT * FROM admission_history"
    );
}


/* ============= 10. DISCHARGED PATIENTS ============ */

void viewDischargedPatients(void)
{
    printf("\n===== DISCHARGED PATIENTS =====\n");

    showAdmissionRecords(
        "SELECT * FROM admissions "
        "WHERE admission_status = 'Discharged'"
    );
}


/* ============= ADMISSION MANAGEMENT MENU ========= */

void admissionMenu(void)
{
    int choice;
    int ch;

    while (1)
    {
        printf("\n====================================\n");
        printf("       ADMISSION MANAGEMENT\n");
        printf("====================================\n");

        printf("1. View All Patients\n");
        printf("2. Register New Patient\n");
        printf("3. Admit Patient\n");
        printf("4. View All Admissions\n");
        printf("5. Search Admission\n");
        printf("6. Allocate Bed\n");
        printf("7. Discharge Patient\n");
        printf("8. View Active Admissions\n");
        printf("9. View Admission History\n");
        printf("10. View Discharged Patients\n");
        printf("0. Back to Main Menu\n");

        printf("------------------------------------\n");
        printf("Enter your choice: ");

        /* Validate menu input */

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
                viewPatients();
                break;

            case 2:
                registerPatient();
                break;

            case 3:
                admitPatient();
                break;

            case 4:
                viewAdmissions();
                break;

            case 5:
                searchAdmission();
                break;

            case 6:
                allocateBed();
                break;

            case 7:
                dischargePatient();
                break;

            case 8:
                viewActiveAdmissions();
                break;

            case 9:
                viewAdmissionHistory();
                break;

            case 10:
                viewDischargedPatients();
                break;

            case 0:
                return;

            default:
                printf("Invalid Choice.\n");
        }

        /* Clear remaining input characters */

        while ((ch = getchar()) != '\n' &&
               ch != EOF)
        {
        }
    }
}

/* ================= END OF FILE =================== */