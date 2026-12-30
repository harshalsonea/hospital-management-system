-- MySQL dump 10.13  Distrib 8.4.13, for Win64 (x86_64)
--
-- Host: localhost    Database: hospital_operations_advanced
-- ------------------------------------------------------
-- Server version	8.4.13

/*!40101 SET @OLD_CHARACTER_SET_CLIENT=@@CHARACTER_SET_CLIENT */;
/*!40101 SET @OLD_CHARACTER_SET_RESULTS=@@CHARACTER_SET_RESULTS */;
/*!40101 SET @OLD_COLLATION_CONNECTION=@@COLLATION_CONNECTION */;
/*!50503 SET NAMES utf8mb4 */;
/*!40103 SET @OLD_TIME_ZONE=@@TIME_ZONE */;
/*!40103 SET TIME_ZONE='+00:00' */;
/*!40014 SET @OLD_UNIQUE_CHECKS=@@UNIQUE_CHECKS, UNIQUE_CHECKS=0 */;
/*!40014 SET @OLD_FOREIGN_KEY_CHECKS=@@FOREIGN_KEY_CHECKS, FOREIGN_KEY_CHECKS=0 */;
/*!40101 SET @OLD_SQL_MODE=@@SQL_MODE, SQL_MODE='NO_AUTO_VALUE_ON_ZERO' */;
/*!40111 SET @OLD_SQL_NOTES=@@SQL_NOTES, SQL_NOTES=0 */;

--
-- Current Database: `hospital_operations_advanced`
--

CREATE DATABASE /*!32312 IF NOT EXISTS*/ `hospital_operations_advanced` /*!40100 DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci */ /*!80016 DEFAULT ENCRYPTION='N' */;

USE `hospital_operations_advanced`;

--
-- Table structure for table `admission_history`
--

DROP TABLE IF EXISTS `admission_history`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `admission_history` (
  `history_id` int NOT NULL AUTO_INCREMENT,
  `admission_id` int NOT NULL,
  `previous_status` varchar(50) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `new_status` varchar(50) COLLATE utf8mb4_unicode_ci NOT NULL,
  `remarks` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`history_id`),
  KEY `admission_id` (`admission_id`),
  CONSTRAINT `admission_history_ibfk_1` FOREIGN KEY (`admission_id`) REFERENCES `admissions` (`admission_id`)
) ENGINE=InnoDB AUTO_INCREMENT=3 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `admission_history`
--

LOCK TABLES `admission_history` WRITE;
/*!40000 ALTER TABLE `admission_history` DISABLE KEYS */;
INSERT INTO `admission_history` VALUES (1,1,NULL,'Admitted','New patient admission','2026-12-17 16:10:59'),(2,2,NULL,'Admitted','New patient admission','2026-12-17 17:02:32');
/*!40000 ALTER TABLE `admission_history` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `admissions`
--

DROP TABLE IF EXISTS `admissions`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `admissions` (
  `admission_id` int NOT NULL AUTO_INCREMENT,
  `patient_id` int NOT NULL,
  `department_id` int NOT NULL,
  `doctor_id` int DEFAULT NULL,
  `admission_date` datetime NOT NULL DEFAULT CURRENT_TIMESTAMP,
  `diagnosis` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `allocated_time` datetime DEFAULT NULL,
  `discharge_date` datetime DEFAULT NULL,
  `admission_status` enum('Admitted','Discharged','Transferred','Cancelled') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'Admitted',
  `active_patient_id` int GENERATED ALWAYS AS ((case when (`admission_status` = _utf8mb4'Admitted') then `patient_id` else NULL end)) STORED,
  PRIMARY KEY (`admission_id`),
  UNIQUE KEY `active_patient_id` (`active_patient_id`),
  KEY `patient_id` (`patient_id`),
  KEY `department_id` (`department_id`),
  KEY `doctor_id` (`doctor_id`),
  CONSTRAINT `admissions_ibfk_1` FOREIGN KEY (`patient_id`) REFERENCES `patients` (`patient_id`),
  CONSTRAINT `admissions_ibfk_2` FOREIGN KEY (`department_id`) REFERENCES `departments` (`department_id`),
  CONSTRAINT `admissions_ibfk_3` FOREIGN KEY (`doctor_id`) REFERENCES `doctors` (`doctor_id`),
  CONSTRAINT `admissions_chk_1` CHECK (((`discharge_date` is null) or (`discharge_date` >= `admission_date`))),
  CONSTRAINT `admissions_chk_2` CHECK (((`admission_status` <> _utf8mb4'Discharged') or (`discharge_date` is not null)))
) ENGINE=InnoDB AUTO_INCREMENT=3 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `admissions`
--

LOCK TABLES `admissions` WRITE;
/*!40000 ALTER TABLE `admissions` DISABLE KEYS */;
INSERT INTO `admissions` (`admission_id`, `patient_id`, `department_id`, `doctor_id`, `admission_date`, `diagnosis`, `allocated_time`, `discharge_date`, `admission_status`) VALUES (1,1,2,3,'2026-12-17 21:40:59',NULL,NULL,NULL,'Admitted'),(2,5,2,3,'2026-12-17 22:32:32',NULL,NULL,NULL,'Admitted');
/*!40000 ALTER TABLE `admissions` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `audit_logs`
--

DROP TABLE IF EXISTS `audit_logs`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `audit_logs` (
  `log_id` bigint NOT NULL AUTO_INCREMENT,
  `user_id` int DEFAULT NULL,
  `module_name` varchar(100) COLLATE utf8mb4_unicode_ci NOT NULL,
  `action_type` varchar(100) COLLATE utf8mb4_unicode_ci NOT NULL,
  `record_id` int DEFAULT NULL,
  `description` text COLLATE utf8mb4_unicode_ci,
  `action_time` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`log_id`),
  KEY `user_id` (`user_id`),
  CONSTRAINT `audit_logs_ibfk_1` FOREIGN KEY (`user_id`) REFERENCES `users` (`user_id`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `audit_logs`
--

LOCK TABLES `audit_logs` WRITE;
/*!40000 ALTER TABLE `audit_logs` DISABLE KEYS */;
/*!40000 ALTER TABLE `audit_logs` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Temporary view structure for view `available_beds`
--

DROP TABLE IF EXISTS `available_beds`;
/*!50001 DROP VIEW IF EXISTS `available_beds`*/;
SET @saved_cs_client     = @@character_set_client;
/*!50503 SET character_set_client = utf8mb4 */;
/*!50001 CREATE VIEW `available_beds` AS SELECT 
 1 AS `bed_id`,
 1 AS `bed_number`,
 1 AS `room_number`,
 1 AS `department_name`,
 1 AS `type_name`,
 1 AS `bed_status`*/;
SET character_set_client = @saved_cs_client;

--
-- Temporary view structure for view `available_doctors`
--

DROP TABLE IF EXISTS `available_doctors`;
/*!50001 DROP VIEW IF EXISTS `available_doctors`*/;
SET @saved_cs_client     = @@character_set_client;
/*!50503 SET character_set_client = utf8mb4 */;
/*!50001 CREATE VIEW `available_doctors` AS SELECT 
 1 AS `doctor_id`,
 1 AS `doctor_name`,
 1 AS `specialization`,
 1 AS `department_name`,
 1 AS `room_number`,
 1 AS `availability`*/;
SET character_set_client = @saved_cs_client;

--
-- Table structure for table `bed_allocations`
--

DROP TABLE IF EXISTS `bed_allocations`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `bed_allocations` (
  `allocation_id` int NOT NULL AUTO_INCREMENT,
  `admission_id` int NOT NULL,
  `bed_id` int NOT NULL,
  `allocated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `released_at` timestamp NULL DEFAULT NULL,
  `allocation_status` enum('Active','Released') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'Active',
  `active_bed_id` int GENERATED ALWAYS AS ((case when (`allocation_status` = _utf8mb4'Active') then `bed_id` else NULL end)) STORED,
  `active_admission_id` int GENERATED ALWAYS AS ((case when (`allocation_status` = _utf8mb4'Active') then `admission_id` else NULL end)) STORED,
  PRIMARY KEY (`allocation_id`),
  UNIQUE KEY `active_bed_id` (`active_bed_id`),
  UNIQUE KEY `active_admission_id` (`active_admission_id`),
  KEY `admission_id` (`admission_id`),
  KEY `bed_id` (`bed_id`),
  CONSTRAINT `bed_allocations_ibfk_1` FOREIGN KEY (`admission_id`) REFERENCES `admissions` (`admission_id`),
  CONSTRAINT `bed_allocations_ibfk_2` FOREIGN KEY (`bed_id`) REFERENCES `beds` (`bed_id`),
  CONSTRAINT `bed_allocations_chk_1` CHECK (((`released_at` is null) or (`released_at` >= `allocated_at`))),
  CONSTRAINT `bed_allocations_chk_2` CHECK ((((`allocation_status` = _utf8mb4'Active') and (`released_at` is null)) or ((`allocation_status` = _utf8mb4'Released') and (`released_at` is not null))))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `bed_allocations`
--

LOCK TABLES `bed_allocations` WRITE;
/*!40000 ALTER TABLE `bed_allocations` DISABLE KEYS */;
/*!40000 ALTER TABLE `bed_allocations` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `bed_transfers`
--

DROP TABLE IF EXISTS `bed_transfers`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `bed_transfers` (
  `transfer_id` int NOT NULL AUTO_INCREMENT,
  `admission_id` int NOT NULL,
  `old_bed_id` int NOT NULL,
  `new_bed_id` int NOT NULL,
  `transfer_reason` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `transfer_time` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`transfer_id`),
  KEY `admission_id` (`admission_id`),
  KEY `old_bed_id` (`old_bed_id`),
  KEY `new_bed_id` (`new_bed_id`),
  CONSTRAINT `bed_transfers_ibfk_1` FOREIGN KEY (`admission_id`) REFERENCES `admissions` (`admission_id`),
  CONSTRAINT `bed_transfers_ibfk_2` FOREIGN KEY (`old_bed_id`) REFERENCES `beds` (`bed_id`),
  CONSTRAINT `bed_transfers_ibfk_3` FOREIGN KEY (`new_bed_id`) REFERENCES `beds` (`bed_id`),
  CONSTRAINT `bed_transfers_chk_1` CHECK ((`old_bed_id` <> `new_bed_id`))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `bed_transfers`
--

LOCK TABLES `bed_transfers` WRITE;
/*!40000 ALTER TABLE `bed_transfers` DISABLE KEYS */;
/*!40000 ALTER TABLE `bed_transfers` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `beds`
--

DROP TABLE IF EXISTS `beds`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `beds` (
  `bed_id` int NOT NULL AUTO_INCREMENT,
  `room_id` int NOT NULL,
  `bed_number` varchar(30) COLLATE utf8mb4_unicode_ci NOT NULL,
  `bed_status` enum('Available','Occupied','Maintenance','Cleaning','Reserved') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT 'Available',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`bed_id`),
  UNIQUE KEY `room_id` (`room_id`,`bed_number`),
  CONSTRAINT `beds_ibfk_1` FOREIGN KEY (`room_id`) REFERENCES `rooms` (`room_id`)
) ENGINE=InnoDB AUTO_INCREMENT=5 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `beds`
--

LOCK TABLES `beds` WRITE;
/*!40000 ALTER TABLE `beds` DISABLE KEYS */;
INSERT INTO `beds` VALUES (1,1,'101','Cleaning','2026-12-17 15:49:47'),(2,1,'1','Available','2026-12-17 15:50:18'),(3,1,'5','Available','2026-12-17 15:51:54'),(4,1,'6','Reserved','2026-12-18 06:23:25');
/*!40000 ALTER TABLE `beds` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Temporary view structure for view `department_bed_report`
--

DROP TABLE IF EXISTS `department_bed_report`;
/*!50001 DROP VIEW IF EXISTS `department_bed_report`*/;
SET @saved_cs_client     = @@character_set_client;
/*!50503 SET character_set_client = utf8mb4 */;
/*!50001 CREATE VIEW `department_bed_report` AS SELECT 
 1 AS `department_id`,
 1 AS `department_name`,
 1 AS `total_beds`,
 1 AS `available_beds`,
 1 AS `occupied_beds`,
 1 AS `maintenance_beds`*/;
SET character_set_client = @saved_cs_client;

--
-- Table structure for table `department_capacity`
--

DROP TABLE IF EXISTS `department_capacity`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `department_capacity` (
  `capacity_id` int NOT NULL AUTO_INCREMENT,
  `department_id` int NOT NULL,
  `total_capacity` int NOT NULL DEFAULT '0',
  `occupied_capacity` int NOT NULL DEFAULT '0',
  `available_capacity` int GENERATED ALWAYS AS ((`total_capacity` - `occupied_capacity`)) STORED,
  PRIMARY KEY (`capacity_id`),
  UNIQUE KEY `department_id` (`department_id`),
  CONSTRAINT `department_capacity_ibfk_1` FOREIGN KEY (`department_id`) REFERENCES `departments` (`department_id`),
  CONSTRAINT `department_capacity_chk_1` CHECK ((`total_capacity` >= 0)),
  CONSTRAINT `department_capacity_chk_2` CHECK ((`occupied_capacity` >= 0)),
  CONSTRAINT `department_capacity_chk_3` CHECK ((`occupied_capacity` <= `total_capacity`))
) ENGINE=InnoDB AUTO_INCREMENT=11 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `department_capacity`
--

LOCK TABLES `department_capacity` WRITE;
/*!40000 ALTER TABLE `department_capacity` DISABLE KEYS */;
INSERT INTO `department_capacity` (`capacity_id`, `department_id`, `total_capacity`, `occupied_capacity`) VALUES (1,1,30,10),(2,2,25,5),(3,3,40,15),(4,4,50,20),(5,5,20,8);
/*!40000 ALTER TABLE `department_capacity` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `departments`
--

DROP TABLE IF EXISTS `departments`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `departments` (
  `department_id` int NOT NULL AUTO_INCREMENT,
  `department_name` varchar(100) COLLATE utf8mb4_unicode_ci NOT NULL,
  `department_head` varchar(100) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `floor_no` int DEFAULT NULL,
  `phone` varchar(20) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `opening_time` time DEFAULT NULL,
  `closing_time` time DEFAULT NULL,
  `department_status` enum('Active','Inactive') COLLATE utf8mb4_unicode_ci DEFAULT 'Active',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`department_id`),
  UNIQUE KEY `department_name` (`department_name`)
) ENGINE=InnoDB AUTO_INCREMENT=14 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `departments`
--

LOCK TABLES `departments` WRITE;
/*!40000 ALTER TABLE `departments` DISABLE KEYS */;
INSERT INTO `departments` VALUES (1,'Cardiology',NULL,1,NULL,'09:00:00','18:00:00','Active','2026-12-17 14:08:21'),(2,'Neurology',NULL,2,NULL,'09:00:00','18:00:00','Active','2026-12-17 14:08:21'),(3,'Orthopedics',NULL,3,NULL,'09:00:00','18:00:00','Active','2026-12-17 14:08:21'),(4,'General Medicine',NULL,1,NULL,'08:00:00','20:00:00','Active','2026-12-17 14:08:21'),(5,'Emergency',NULL,0,NULL,'00:00:00','23:59:59','Active','2026-12-17 14:08:21'),(11,'nephro',NULL,4,NULL,'09:00:00','18:00:00','Active','2026-12-17 15:31:57'),(13,'dermatology',NULL,NULL,NULL,NULL,NULL,'Active','2026-12-18 06:03:17');
/*!40000 ALTER TABLE `departments` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `doctor_leave`
--

DROP TABLE IF EXISTS `doctor_leave`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `doctor_leave` (
  `leave_id` int NOT NULL AUTO_INCREMENT,
  `doctor_id` int NOT NULL,
  `start_date` date NOT NULL,
  `end_date` date NOT NULL,
  `reason` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `leave_status` enum('Pending','Approved','Rejected','Cancelled') COLLATE utf8mb4_unicode_ci DEFAULT 'Pending',
  PRIMARY KEY (`leave_id`),
  KEY `doctor_id` (`doctor_id`),
  CONSTRAINT `doctor_leave_ibfk_1` FOREIGN KEY (`doctor_id`) REFERENCES `doctors` (`doctor_id`),
  CONSTRAINT `doctor_leave_chk_1` CHECK ((`end_date` >= `start_date`))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `doctor_leave`
--

LOCK TABLES `doctor_leave` WRITE;
/*!40000 ALTER TABLE `doctor_leave` DISABLE KEYS */;
/*!40000 ALTER TABLE `doctor_leave` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `doctor_schedule`
--

DROP TABLE IF EXISTS `doctor_schedule`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `doctor_schedule` (
  `schedule_id` int NOT NULL AUTO_INCREMENT,
  `doctor_id` int NOT NULL,
  `working_day` enum('Monday','Tuesday','Wednesday','Thursday','Friday','Saturday','Sunday') COLLATE utf8mb4_unicode_ci NOT NULL,
  `start_time` time NOT NULL,
  `end_time` time NOT NULL,
  `maximum_patients` int DEFAULT '20',
  PRIMARY KEY (`schedule_id`),
  UNIQUE KEY `doctor_id` (`doctor_id`,`working_day`,`start_time`),
  CONSTRAINT `doctor_schedule_ibfk_1` FOREIGN KEY (`doctor_id`) REFERENCES `doctors` (`doctor_id`),
  CONSTRAINT `doctor_schedule_chk_1` CHECK ((`end_time` > `start_time`)),
  CONSTRAINT `doctor_schedule_chk_2` CHECK ((`maximum_patients` > 0))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `doctor_schedule`
--

LOCK TABLES `doctor_schedule` WRITE;
/*!40000 ALTER TABLE `doctor_schedule` DISABLE KEYS */;
/*!40000 ALTER TABLE `doctor_schedule` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `doctors`
--

DROP TABLE IF EXISTS `doctors`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `doctors` (
  `doctor_id` int NOT NULL AUTO_INCREMENT,
  `doctor_name` varchar(150) COLLATE utf8mb4_unicode_ci NOT NULL,
  `specialization` varchar(100) COLLATE utf8mb4_unicode_ci NOT NULL,
  `qualification` varchar(150) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `registration_number` varchar(100) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `phone` varchar(20) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `email` varchar(150) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `department_id` int NOT NULL,
  `room_id` int DEFAULT NULL,
  `experience_years` int DEFAULT '0',
  `availability` enum('Available','Busy','On Leave','Off Duty') COLLATE utf8mb4_unicode_ci DEFAULT 'Available',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`doctor_id`),
  UNIQUE KEY `registration_number` (`registration_number`),
  KEY `department_id` (`department_id`),
  KEY `room_id` (`room_id`),
  CONSTRAINT `doctors_ibfk_1` FOREIGN KEY (`department_id`) REFERENCES `departments` (`department_id`),
  CONSTRAINT `doctors_ibfk_2` FOREIGN KEY (`room_id`) REFERENCES `rooms` (`room_id`),
  CONSTRAINT `doctors_chk_1` CHECK ((`experience_years` >= 0))
) ENGINE=InnoDB AUTO_INCREMENT=8 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `doctors`
--

LOCK TABLES `doctors` WRITE;
/*!40000 ALTER TABLE `doctors` DISABLE KEYS */;
INSERT INTO `doctors` VALUES (1,'dr.harshal','orthopadic',NULL,NULL,NULL,NULL,1,NULL,0,'On Leave','2026-12-17 14:15:16'),(2,'dr.satya','cardio',NULL,NULL,NULL,NULL,1,NULL,0,'Available','2026-12-17 15:06:26'),(3,'dr.patil','neurology',NULL,NULL,NULL,NULL,2,NULL,0,'Available','2026-12-17 16:09:54'),(4,'dr.sahil','nephro',NULL,NULL,NULL,NULL,11,NULL,0,'Available','2026-12-17 16:57:05'),(5,'dr.dileep','ortho',NULL,NULL,NULL,NULL,3,NULL,0,'Busy','2026-12-17 16:58:00'),(6,'dr.kunal\'','cardiology',NULL,NULL,NULL,NULL,5,NULL,0,'Available','2026-12-17 16:58:37'),(7,'dr.aryan','neurologist',NULL,NULL,'9987477455',NULL,2,NULL,0,'Available','2026-12-18 05:54:25');
/*!40000 ALTER TABLE `doctors` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `emergency_cases`
--

DROP TABLE IF EXISTS `emergency_cases`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `emergency_cases` (
  `emergency_id` int NOT NULL AUTO_INCREMENT,
  `patient_id` int NOT NULL,
  `department_id` int DEFAULT NULL,
  `doctor_id` int DEFAULT NULL,
  `emergency_type` varchar(150) COLLATE utf8mb4_unicode_ci NOT NULL,
  `description` text COLLATE utf8mb4_unicode_ci,
  `severity` enum('Low','Medium','High','Critical') COLLATE utf8mb4_unicode_ci NOT NULL,
  `arrival_time` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  `case_status` enum('Waiting','In Treatment','Admitted','Transferred','Discharged') COLLATE utf8mb4_unicode_ci DEFAULT 'Waiting',
  PRIMARY KEY (`emergency_id`),
  KEY `patient_id` (`patient_id`),
  KEY `department_id` (`department_id`),
  KEY `doctor_id` (`doctor_id`),
  CONSTRAINT `emergency_cases_ibfk_1` FOREIGN KEY (`patient_id`) REFERENCES `patients` (`patient_id`),
  CONSTRAINT `emergency_cases_ibfk_2` FOREIGN KEY (`department_id`) REFERENCES `departments` (`department_id`),
  CONSTRAINT `emergency_cases_ibfk_3` FOREIGN KEY (`doctor_id`) REFERENCES `doctors` (`doctor_id`)
) ENGINE=InnoDB AUTO_INCREMENT=8 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `emergency_cases`
--

LOCK TABLES `emergency_cases` WRITE;
/*!40000 ALTER TABLE `emergency_cases` DISABLE KEYS */;
INSERT INTO `emergency_cases` VALUES (3,2,3,5,'accident','crashed by car','Medium','2026-12-18 05:36:47','Discharged'),(7,4,NULL,NULL,'pregenant','it an emergency','Critical','2026-12-18 05:45:36','Waiting');
/*!40000 ALTER TABLE `emergency_cases` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `emergency_history`
--

DROP TABLE IF EXISTS `emergency_history`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `emergency_history` (
  `history_id` int NOT NULL AUTO_INCREMENT,
  `emergency_id` int NOT NULL,
  `previous_status` varchar(50) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `new_status` varchar(50) COLLATE utf8mb4_unicode_ci NOT NULL,
  `remarks` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `updated_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`history_id`),
  KEY `emergency_id` (`emergency_id`),
  CONSTRAINT `emergency_history_ibfk_1` FOREIGN KEY (`emergency_id`) REFERENCES `emergency_cases` (`emergency_id`)
) ENGINE=InnoDB AUTO_INCREMENT=5 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `emergency_history`
--

LOCK TABLES `emergency_history` WRITE;
/*!40000 ALTER TABLE `emergency_history` DISABLE KEYS */;
INSERT INTO `emergency_history` VALUES (1,3,NULL,'Waiting','Emergency case registered','2026-12-18 05:36:47'),(2,3,'Waiting','In Treatment','Status updated','2026-12-18 05:40:11'),(3,7,NULL,'Waiting','Emergency case registered','2026-12-18 05:45:36'),(4,3,'In Treatment','Discharged','Status updated','2026-12-18 05:46:23');
/*!40000 ALTER TABLE `emergency_history` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `patients`
--

DROP TABLE IF EXISTS `patients`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `patients` (
  `patient_id` int NOT NULL AUTO_INCREMENT,
  `patient_name` varchar(150) COLLATE utf8mb4_unicode_ci NOT NULL,
  `age` int NOT NULL,
  `gender` enum('Male','Female','Other') COLLATE utf8mb4_unicode_ci NOT NULL,
  `blood_group` varchar(10) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `phone` varchar(20) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `address` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `emergency_contact` varchar(20) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `registered_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`patient_id`),
  CONSTRAINT `patients_chk_1` CHECK ((`age` between 0 and 130))
) ENGINE=InnoDB AUTO_INCREMENT=8 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `patients`
--

LOCK TABLES `patients` WRITE;
/*!40000 ALTER TABLE `patients` DISABLE KEYS */;
INSERT INTO `patients` VALUES (1,'sarvesh',19,'Male','O+','7894514156',NULL,NULL,'2026-12-17 15:59:37'),(2,'pratik',20,'Male','B+','7418529630',NULL,NULL,'2026-12-17 16:00:08'),(3,'Nikhil',75,'Male','A+','8529637410',NULL,NULL,'2026-12-17 16:06:23'),(4,'riya',35,'Female','B+','9637418520',NULL,NULL,'2026-12-17 16:06:50'),(5,'krupa',25,'Female','A-','7777788888',NULL,NULL,'2026-12-17 16:59:52'),(6,'jetha',56,'Male','B-','8888899999',NULL,NULL,'2026-12-17 17:00:47'),(7,'shubh',20,'Female','B+',NULL,NULL,'7894561233','2026-12-18 06:50:31');
/*!40000 ALTER TABLE `patients` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `room_maintenance`
--

DROP TABLE IF EXISTS `room_maintenance`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `room_maintenance` (
  `maintenance_id` int NOT NULL AUTO_INCREMENT,
  `room_id` int NOT NULL,
  `maintenance_reason` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  `start_date` datetime DEFAULT CURRENT_TIMESTAMP,
  `end_date` datetime DEFAULT NULL,
  `maintenance_status` enum('Pending','In Progress','Completed','Cancelled') COLLATE utf8mb4_unicode_ci DEFAULT 'Pending',
  PRIMARY KEY (`maintenance_id`),
  KEY `room_id` (`room_id`),
  CONSTRAINT `room_maintenance_ibfk_1` FOREIGN KEY (`room_id`) REFERENCES `rooms` (`room_id`),
  CONSTRAINT `room_maintenance_chk_1` CHECK (((`end_date` is null) or (`end_date` >= `start_date`)))
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `room_maintenance`
--

LOCK TABLES `room_maintenance` WRITE;
/*!40000 ALTER TABLE `room_maintenance` DISABLE KEYS */;
/*!40000 ALTER TABLE `room_maintenance` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `room_types`
--

DROP TABLE IF EXISTS `room_types`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `room_types` (
  `room_type_id` int NOT NULL AUTO_INCREMENT,
  `type_name` varchar(100) COLLATE utf8mb4_unicode_ci NOT NULL,
  `description` varchar(255) COLLATE utf8mb4_unicode_ci DEFAULT NULL,
  PRIMARY KEY (`room_type_id`),
  UNIQUE KEY `type_name` (`type_name`)
) ENGINE=InnoDB AUTO_INCREMENT=6 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `room_types`
--

LOCK TABLES `room_types` WRITE;
/*!40000 ALTER TABLE `room_types` DISABLE KEYS */;
INSERT INTO `room_types` VALUES (1,'General Ward',NULL),(2,'Private Room',NULL),(3,'ICU',NULL),(4,'Emergency',NULL),(5,'Semi Private Room',NULL);
/*!40000 ALTER TABLE `room_types` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `rooms`
--

DROP TABLE IF EXISTS `rooms`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `rooms` (
  `room_id` int NOT NULL AUTO_INCREMENT,
  `room_number` varchar(20) COLLATE utf8mb4_unicode_ci NOT NULL,
  `department_id` int NOT NULL,
  `room_type_id` int NOT NULL,
  `floor_no` int NOT NULL,
  `maximum_beds` int NOT NULL DEFAULT '1',
  `room_status` enum('Available','Occupied','Maintenance','Closed') COLLATE utf8mb4_unicode_ci DEFAULT 'Available',
  PRIMARY KEY (`room_id`),
  UNIQUE KEY `room_number` (`room_number`),
  KEY `department_id` (`department_id`),
  KEY `room_type_id` (`room_type_id`),
  CONSTRAINT `rooms_ibfk_1` FOREIGN KEY (`department_id`) REFERENCES `departments` (`department_id`),
  CONSTRAINT `rooms_ibfk_2` FOREIGN KEY (`room_type_id`) REFERENCES `room_types` (`room_type_id`),
  CONSTRAINT `rooms_chk_1` CHECK ((`maximum_beds` > 0))
) ENGINE=InnoDB AUTO_INCREMENT=4 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `rooms`
--

LOCK TABLES `rooms` WRITE;
/*!40000 ALTER TABLE `rooms` DISABLE KEYS */;
INSERT INTO `rooms` VALUES (1,'101',1,1,1,120,'Available'),(2,'201',2,2,2,50,'Maintenance'),(3,'202',3,5,2,100,'Available');
/*!40000 ALTER TABLE `rooms` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `users`
--

DROP TABLE IF EXISTS `users`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
/*!50503 SET character_set_client = utf8mb4 */;
CREATE TABLE `users` (
  `user_id` int NOT NULL AUTO_INCREMENT,
  `username` varchar(100) COLLATE utf8mb4_unicode_ci NOT NULL,
  `password_hash` varchar(255) COLLATE utf8mb4_unicode_ci NOT NULL,
  `full_name` varchar(150) COLLATE utf8mb4_unicode_ci NOT NULL,
  `role` enum('Admin','Doctor','Receptionist','Operator') COLLATE utf8mb4_unicode_ci NOT NULL,
  `account_status` enum('Active','Inactive') COLLATE utf8mb4_unicode_ci DEFAULT 'Active',
  `created_at` timestamp NULL DEFAULT CURRENT_TIMESTAMP,
  PRIMARY KEY (`user_id`),
  UNIQUE KEY `username` (`username`)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `users`
--

LOCK TABLES `users` WRITE;
/*!40000 ALTER TABLE `users` DISABLE KEYS */;
/*!40000 ALTER TABLE `users` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Dumping events for database 'hospital_operations_advanced'
--

--
-- Dumping routines for database 'hospital_operations_advanced'
--

--
-- Current Database: `hospital_operations_advanced`
--

USE `hospital_operations_advanced`;

--
-- Final view structure for view `available_beds`
--

/*!50001 DROP VIEW IF EXISTS `available_beds`*/;
/*!50001 SET @saved_cs_client          = @@character_set_client */;
/*!50001 SET @saved_cs_results         = @@character_set_results */;
/*!50001 SET @saved_col_connection     = @@collation_connection */;
/*!50001 SET character_set_client      = utf8mb4 */;
/*!50001 SET character_set_results     = utf8mb4 */;
/*!50001 SET collation_connection      = utf8mb4_0900_ai_ci */;
/*!50001 CREATE ALGORITHM=UNDEFINED */
/*!50013 DEFINER=`root`@`localhost` SQL SECURITY DEFINER */
/*!50001 VIEW `available_beds` AS select `b`.`bed_id` AS `bed_id`,`b`.`bed_number` AS `bed_number`,`r`.`room_number` AS `room_number`,`dp`.`department_name` AS `department_name`,`rt`.`type_name` AS `type_name`,`b`.`bed_status` AS `bed_status` from (((`beds` `b` join `rooms` `r` on((`b`.`room_id` = `r`.`room_id`))) join `departments` `dp` on((`r`.`department_id` = `dp`.`department_id`))) join `room_types` `rt` on((`r`.`room_type_id` = `rt`.`room_type_id`))) where ((`b`.`bed_status` = 'Available') and (`r`.`room_status` = 'Available') and exists(select 1 from `bed_allocations` `ba` where ((`ba`.`bed_id` = `b`.`bed_id`) and (`ba`.`allocation_status` = 'Active'))) is false) */;
/*!50001 SET character_set_client      = @saved_cs_client */;
/*!50001 SET character_set_results     = @saved_cs_results */;
/*!50001 SET collation_connection      = @saved_col_connection */;

--
-- Final view structure for view `available_doctors`
--

/*!50001 DROP VIEW IF EXISTS `available_doctors`*/;
/*!50001 SET @saved_cs_client          = @@character_set_client */;
/*!50001 SET @saved_cs_results         = @@character_set_results */;
/*!50001 SET @saved_col_connection     = @@collation_connection */;
/*!50001 SET character_set_client      = utf8mb4 */;
/*!50001 SET character_set_results     = utf8mb4 */;
/*!50001 SET collation_connection      = utf8mb4_0900_ai_ci */;
/*!50001 CREATE ALGORITHM=UNDEFINED */
/*!50013 DEFINER=`root`@`localhost` SQL SECURITY DEFINER */
/*!50001 VIEW `available_doctors` AS select `d`.`doctor_id` AS `doctor_id`,`d`.`doctor_name` AS `doctor_name`,`d`.`specialization` AS `specialization`,`dp`.`department_name` AS `department_name`,`r`.`room_number` AS `room_number`,`d`.`availability` AS `availability` from ((`doctors` `d` join `departments` `dp` on((`d`.`department_id` = `dp`.`department_id`))) left join `rooms` `r` on((`d`.`room_id` = `r`.`room_id`))) where (`d`.`availability` = 'Available') */;
/*!50001 SET character_set_client      = @saved_cs_client */;
/*!50001 SET character_set_results     = @saved_cs_results */;
/*!50001 SET collation_connection      = @saved_col_connection */;

--
-- Final view structure for view `department_bed_report`
--

/*!50001 DROP VIEW IF EXISTS `department_bed_report`*/;
/*!50001 SET @saved_cs_client          = @@character_set_client */;
/*!50001 SET @saved_cs_results         = @@character_set_results */;
/*!50001 SET @saved_col_connection     = @@collation_connection */;
/*!50001 SET character_set_client      = utf8mb4 */;
/*!50001 SET character_set_results     = utf8mb4 */;
/*!50001 SET collation_connection      = utf8mb4_0900_ai_ci */;
/*!50001 CREATE ALGORITHM=UNDEFINED */
/*!50013 DEFINER=`root`@`localhost` SQL SECURITY DEFINER */
/*!50001 VIEW `department_bed_report` AS select `dp`.`department_id` AS `department_id`,`dp`.`department_name` AS `department_name`,count(`b`.`bed_id`) AS `total_beds`,sum((case when (`b`.`bed_status` = 'Available') then 1 else 0 end)) AS `available_beds`,sum((case when (`b`.`bed_status` = 'Occupied') then 1 else 0 end)) AS `occupied_beds`,sum((case when (`b`.`bed_status` = 'Maintenance') then 1 else 0 end)) AS `maintenance_beds` from ((`departments` `dp` left join `rooms` `r` on((`dp`.`department_id` = `r`.`department_id`))) left join `beds` `b` on((`r`.`room_id` = `b`.`room_id`))) group by `dp`.`department_id`,`dp`.`department_name` */;
/*!50001 SET character_set_client      = @saved_cs_client */;
/*!50001 SET character_set_results     = @saved_cs_results */;
/*!50001 SET collation_connection      = @saved_col_connection */;
/*!40103 SET TIME_ZONE=@OLD_TIME_ZONE */;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;

-- Dump completed on 2026-12-18 14:09:07
