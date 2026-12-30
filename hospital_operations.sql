
-- =============================================
-- HOSPITAL MANAGEMENT SYSTEM
-- GROUP 2: ADVANCED HOSPITAL OPERATIONS
-- DATABASE: MySQL 8.4
-- =============================================

CREATE DATABASE IF NOT EXISTS hospital_operations_advanced
CHARACTER SET utf8mb4
COLLATE utf8mb4_unicode_ci;

USE hospital_operations_advanced;

-- =============================================
-- 01. USERS
-- =============================================

CREATE TABLE IF NOT EXISTS users (
    user_id INT AUTO_INCREMENT PRIMARY KEY,
    username VARCHAR(100) NOT NULL UNIQUE,
    password_hash VARCHAR(255) NOT NULL,
    full_name VARCHAR(150) NOT NULL,
    role ENUM(
        'Admin',
        'Doctor',
        'Receptionist',
        'Operator'
    ) NOT NULL,
    account_status ENUM(
        'Active',
        'Inactive'
    ) DEFAULT 'Active',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- =============================================
-- 02. DEPARTMENTS
-- =============================================

CREATE TABLE IF NOT EXISTS departments (
    department_id INT AUTO_INCREMENT PRIMARY KEY,
    department_name VARCHAR(100) NOT NULL UNIQUE,
    department_head VARCHAR(100),
    floor_no INT,
    phone VARCHAR(20),
    opening_time TIME,
    closing_time TIME,
    department_status ENUM(
        'Active',
        'Inactive'
    ) DEFAULT 'Active',
    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
);

-- =============================================
-- 03. DEPARTMENT CAPACITY
-- =============================================

CREATE TABLE IF NOT EXISTS department_capacity (
    capacity_id INT AUTO_INCREMENT PRIMARY KEY,
    department_id INT NOT NULL UNIQUE,
    total_capacity INT NOT NULL DEFAULT 0,
    occupied_capacity INT NOT NULL DEFAULT 0,

    available_capacity INT GENERATED ALWAYS AS (
        total_capacity - occupied_capacity
    ) STORED,

    CHECK (total_capacity >= 0),
    CHECK (occupied_capacity >= 0),
    CHECK (occupied_capacity <= total_capacity),

    FOREIGN KEY (department_id)
        REFERENCES departments(department_id)
);

-- =============================================
-- 04. ROOM TYPES
-- =============================================

CREATE TABLE IF NOT EXISTS room_types (
    room_type_id INT AUTO_INCREMENT PRIMARY KEY,
    type_name VARCHAR(100) NOT NULL UNIQUE,
    description VARCHAR(255)
);

INSERT IGNORE INTO room_types (type_name)
VALUES
    ('General Ward'),
    ('Private Room'),
    ('ICU'),
    ('Emergency'),
    ('Semi Private Room');

-- =============================================
-- 05. ROOM MANAGEMENT
-- =============================================

CREATE TABLE IF NOT EXISTS rooms (
    room_id INT AUTO_INCREMENT PRIMARY KEY,
    room_number VARCHAR(20) NOT NULL UNIQUE,
    department_id INT NOT NULL,
    room_type_id INT NOT NULL,
    floor_no INT NOT NULL,
    maximum_beds INT NOT NULL DEFAULT 1,

    room_status ENUM(
        'Available',
        'Occupied',
        'Maintenance',
        'Closed'
    ) DEFAULT 'Available',

    CHECK (maximum_beds > 0),

    FOREIGN KEY (department_id)
        REFERENCES departments(department_id),

    FOREIGN KEY (room_type_id)
        REFERENCES room_types(room_type_id)
);

-- =============================================
-- 06. DOCTOR MANAGEMENT
-- =============================================

CREATE TABLE IF NOT EXISTS doctors (
    doctor_id INT AUTO_INCREMENT PRIMARY KEY,
    doctor_name VARCHAR(150) NOT NULL,
    specialization VARCHAR(100) NOT NULL,
    qualification VARCHAR(150),
    registration_number VARCHAR(100) UNIQUE,
    phone VARCHAR(20),
    email VARCHAR(150),
    department_id INT NOT NULL,
    room_id INT,
    experience_years INT DEFAULT 0,

    availability ENUM(
        'Available',
        'Busy',
        'On Leave',
        'Off Duty'
    ) DEFAULT 'Available',

    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    CHECK (experience_years >= 0),

    FOREIGN KEY (department_id)
        REFERENCES departments(department_id),

    FOREIGN KEY (room_id)
        REFERENCES rooms(room_id)
);

-- =============================================
-- 07. DOCTOR SCHEDULE
-- =============================================

CREATE TABLE IF NOT EXISTS doctor_schedule (
    schedule_id INT AUTO_INCREMENT PRIMARY KEY,
    doctor_id INT NOT NULL,

    working_day ENUM(
        'Monday',
        'Tuesday',
        'Wednesday',
        'Thursday',
        'Friday',
        'Saturday',
        'Sunday'
    ) NOT NULL,

    start_time TIME NOT NULL,
    end_time TIME NOT NULL,
    maximum_patients INT DEFAULT 20,

    CHECK (end_time > start_time),
    CHECK (maximum_patients > 0),

    UNIQUE (doctor_id, working_day, start_time),

    FOREIGN KEY (doctor_id)
        REFERENCES doctors(doctor_id)
);

-- =============================================
-- 08. DOCTOR LEAVE
-- =============================================

CREATE TABLE IF NOT EXISTS doctor_leave (
    leave_id INT AUTO_INCREMENT PRIMARY KEY,
    doctor_id INT NOT NULL,
    start_date DATE NOT NULL,
    end_date DATE NOT NULL,
    reason VARCHAR(255),

    leave_status ENUM(
        'Pending',
        'Approved',
        'Rejected',
        'Cancelled'
    ) DEFAULT 'Pending',

    CHECK (end_date >= start_date),

    FOREIGN KEY (doctor_id)
        REFERENCES doctors(doctor_id)
);

-- =============================================
-- 09. PATIENT MANAGEMENT
-- =============================================

CREATE TABLE IF NOT EXISTS patients (
    patient_id INT AUTO_INCREMENT PRIMARY KEY,
    patient_name VARCHAR(150) NOT NULL,
    age INT NOT NULL,

    gender ENUM(
        'Male',
        'Female',
        'Other'
    ) NOT NULL,

    blood_group VARCHAR(10),
    phone VARCHAR(20),
    address VARCHAR(255),
    emergency_contact VARCHAR(20),
    registered_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    CHECK (age BETWEEN 0 AND 130)
);

-- =============================================
-- 10. EMERGENCY DESK
-- =============================================

CREATE TABLE IF NOT EXISTS emergency_cases (
    emergency_id INT AUTO_INCREMENT PRIMARY KEY,
    patient_id INT NOT NULL,
    department_id INT,
    doctor_id INT,
    emergency_type VARCHAR(150) NOT NULL,
    description TEXT,

    severity ENUM(
        'Low',
        'Medium',
        'High',
        'Critical'
    ) NOT NULL,

    arrival_time TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    case_status ENUM(
        'Waiting',
        'In Treatment',
        'Admitted',
        'Transferred',
        'Discharged'
    ) DEFAULT 'Waiting',

    FOREIGN KEY (patient_id)
        REFERENCES patients(patient_id),

    FOREIGN KEY (department_id)
        REFERENCES departments(department_id),

    FOREIGN KEY (doctor_id)
        REFERENCES doctors(doctor_id)
);

-- =============================================
-- 11. EMERGENCY HISTORY
-- =============================================

CREATE TABLE IF NOT EXISTS emergency_history (
    history_id INT AUTO_INCREMENT PRIMARY KEY,
    emergency_id INT NOT NULL,
    previous_status VARCHAR(50),
    new_status VARCHAR(50) NOT NULL,
    remarks VARCHAR(255),
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    FOREIGN KEY (emergency_id)
        REFERENCES emergency_cases(emergency_id)
);

-- =============================================
-- 12. BED MANAGEMENT
-- =============================================

CREATE TABLE IF NOT EXISTS beds (
    bed_id INT AUTO_INCREMENT PRIMARY KEY,
    room_id INT NOT NULL,
    bed_number VARCHAR(30) NOT NULL,

    bed_status ENUM(
        'Available',
        'Occupied',
        'Maintenance',
        'Cleaning',
        'Reserved'
    ) NOT NULL DEFAULT 'Available',

    created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    UNIQUE (room_id, bed_number),

    FOREIGN KEY (room_id)
        REFERENCES rooms(room_id)
);

-- =============================================
-- 13. ADMISSION MANAGEMENT
-- =============================================

CREATE TABLE IF NOT EXISTS admissions (
    admission_id INT AUTO_INCREMENT PRIMARY KEY,
    patient_id INT NOT NULL,
    department_id INT NOT NULL,
    doctor_id INT,
    admission_date DATETIME NOT NULL
        DEFAULT CURRENT_TIMESTAMP,

    diagnosis VARCHAR(255),
    allocated_time DATETIME,
    discharge_date DATETIME,

    admission_status ENUM(
        'Admitted',
        'Discharged',
        'Transferred',
        'Cancelled'
    ) NOT NULL DEFAULT 'Admitted',

    active_patient_id INT GENERATED ALWAYS AS (
        CASE
            WHEN admission_status = 'Admitted'
            THEN patient_id
            ELSE NULL
        END
    ) STORED,

    UNIQUE (active_patient_id),

    CHECK (
        discharge_date IS NULL
        OR discharge_date >= admission_date
    ),

    CHECK (
        admission_status <> 'Discharged'
        OR discharge_date IS NOT NULL
    ),

    FOREIGN KEY (patient_id)
        REFERENCES patients(patient_id),

    FOREIGN KEY (department_id)
        REFERENCES departments(department_id),

    FOREIGN KEY (doctor_id)
        REFERENCES doctors(doctor_id)
);

-- =============================================
-- 14. ADMISSION HISTORY
-- =============================================

CREATE TABLE IF NOT EXISTS admission_history (
    history_id INT AUTO_INCREMENT PRIMARY KEY,
    admission_id INT NOT NULL,
    previous_status VARCHAR(50),
    new_status VARCHAR(50) NOT NULL,
    remarks VARCHAR(255),
    updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    FOREIGN KEY (admission_id)
        REFERENCES admissions(admission_id)
);

-- =============================================
-- 15. BED ALLOCATIONS
-- =============================================

CREATE TABLE IF NOT EXISTS bed_allocations (
    allocation_id INT AUTO_INCREMENT PRIMARY KEY,
    admission_id INT NOT NULL,
    bed_id INT NOT NULL,
    allocated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
    released_at TIMESTAMP NULL,

    allocation_status ENUM(
        'Active',
        'Released'
    ) NOT NULL DEFAULT 'Active',

    active_bed_id INT GENERATED ALWAYS AS (
        CASE
            WHEN allocation_status = 'Active'
            THEN bed_id
            ELSE NULL
        END
    ) STORED,

    active_admission_id INT GENERATED ALWAYS AS (
        CASE
            WHEN allocation_status = 'Active'
            THEN admission_id
            ELSE NULL
        END
    ) STORED,

    UNIQUE (active_bed_id),
    UNIQUE (active_admission_id),

    CHECK (
        released_at IS NULL
        OR released_at >= allocated_at
    ),

    CHECK (
        (allocation_status = 'Active'
            AND released_at IS NULL)
        OR
        (allocation_status = 'Released'
            AND released_at IS NOT NULL)
    ),

    FOREIGN KEY (admission_id)
        REFERENCES admissions(admission_id),

    FOREIGN KEY (bed_id)
        REFERENCES beds(bed_id)
);

-- =============================================
-- 16. BED TRANSFER
-- =============================================

CREATE TABLE IF NOT EXISTS bed_transfers (
    transfer_id INT AUTO_INCREMENT PRIMARY KEY,
    admission_id INT NOT NULL,
    old_bed_id INT NOT NULL,
    new_bed_id INT NOT NULL,
    transfer_reason VARCHAR(255),
    transfer_time TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    CHECK (old_bed_id <> new_bed_id),

    FOREIGN KEY (admission_id)
        REFERENCES admissions(admission_id),

    FOREIGN KEY (old_bed_id)
        REFERENCES beds(bed_id),

    FOREIGN KEY (new_bed_id)
        REFERENCES beds(bed_id)
);

-- =============================================
-- 17. ROOM MAINTENANCE
-- =============================================

CREATE TABLE IF NOT EXISTS room_maintenance (
    maintenance_id INT AUTO_INCREMENT PRIMARY KEY,
    room_id INT NOT NULL,
    maintenance_reason VARCHAR(255),
    start_date DATETIME DEFAULT CURRENT_TIMESTAMP,
    end_date DATETIME,

    maintenance_status ENUM(
        'Pending',
        'In Progress',
        'Completed',
        'Cancelled'
    ) DEFAULT 'Pending',

    CHECK (
        end_date IS NULL
        OR end_date >= start_date
    ),

    FOREIGN KEY (room_id)
        REFERENCES rooms(room_id)
);

-- =============================================
-- 18. AUDIT LOGS
-- =============================================

CREATE TABLE IF NOT EXISTS audit_logs (
    log_id BIGINT AUTO_INCREMENT PRIMARY KEY,
    user_id INT,
    module_name VARCHAR(100) NOT NULL,
    action_type VARCHAR(100) NOT NULL,
    record_id INT,
    description TEXT,
    action_time TIMESTAMP DEFAULT CURRENT_TIMESTAMP,

    FOREIGN KEY (user_id)
        REFERENCES users(user_id)
);

-- =============================================
-- VIEW 1: AVAILABLE DOCTORS
-- =============================================

CREATE OR REPLACE VIEW available_doctors AS
SELECT
    d.doctor_id,
    d.doctor_name,
    d.specialization,
    dp.department_name,
    r.room_number,
    d.availability
FROM doctors d
JOIN departments dp
    ON d.department_id = dp.department_id
LEFT JOIN rooms r
    ON d.room_id = r.room_id
WHERE d.availability = 'Available';

-- =============================================
-- VIEW 2: AVAILABLE BEDS
-- =============================================

CREATE OR REPLACE VIEW available_beds AS
SELECT
    b.bed_id,
    b.bed_number,
    r.room_number,
    dp.department_name,
    rt.type_name,
    b.bed_status
FROM beds b
JOIN rooms r
    ON b.room_id = r.room_id
JOIN departments dp
    ON r.department_id = dp.department_id
JOIN room_types rt
    ON r.room_type_id = rt.room_type_id
WHERE b.bed_status = 'Available'
AND r.room_status = 'Available'
AND NOT EXISTS (
    SELECT 1
    FROM bed_allocations ba
    WHERE ba.bed_id = b.bed_id
    AND ba.allocation_status = 'Active'
);

-- =============================================
-- VIEW 3: DEPARTMENT BED REPORT
-- =============================================

CREATE OR REPLACE VIEW department_bed_report AS
SELECT
    dp.department_id,
    dp.department_name,
    COUNT(b.bed_id) AS total_beds,

    SUM(
        CASE WHEN b.bed_status = 'Available'
        THEN 1 ELSE 0 END
    ) AS available_beds,

    SUM(
        CASE WHEN b.bed_status = 'Occupied'
        THEN 1 ELSE 0 END
    ) AS occupied_beds,

    SUM(
        CASE WHEN b.bed_status = 'Maintenance'
        THEN 1 ELSE 0 END
    ) AS maintenance_beds

FROM departments dp
LEFT JOIN rooms r
    ON dp.department_id = r.department_id
LEFT JOIN beds b
    ON r.room_id = b.room_id
GROUP BY dp.department_id, dp.department_name;

-- =============================================
-- VERIFY DATABASE
-- =============================================

SELECT DATABASE();

SHOW FULL TABLES;

SELECT COUNT(*) AS total_tables
FROM information_schema.tables
WHERE table_schema = 'hospital_operations_advanced'
AND table_type = 'BASE TABLE';

-- =============================================
-- END OF DATABASE SCRIPT
-- =============================================
