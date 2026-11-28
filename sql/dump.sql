mysqldump: [Warning] Using a password on the command line interface can be insecure.
-- MySQL dump 10.13  Distrib 8.0.12, for Win64 (x86_64)
--
-- Host: localhost    Database: sms_db
-- ------------------------------------------------------
-- Server version	8.0.12

/*!40101 SET @OLD_CHARACTER_SET_CLIENT=@@CHARACTER_SET_CLIENT */;
/*!40101 SET @OLD_CHARACTER_SET_RESULTS=@@CHARACTER_SET_RESULTS */;
/*!40101 SET @OLD_COLLATION_CONNECTION=@@COLLATION_CONNECTION */;
 SET NAMES utf8mb4 ;
/*!40103 SET @OLD_TIME_ZONE=@@TIME_ZONE */;
/*!40103 SET TIME_ZONE='+00:00' */;
/*!40014 SET @OLD_UNIQUE_CHECKS=@@UNIQUE_CHECKS, UNIQUE_CHECKS=0 */;
/*!40014 SET @OLD_FOREIGN_KEY_CHECKS=@@FOREIGN_KEY_CHECKS, FOREIGN_KEY_CHECKS=0 */;
/*!40101 SET @OLD_SQL_MODE=@@SQL_MODE, SQL_MODE='NO_AUTO_VALUE_ON_ZERO' */;
/*!40111 SET @OLD_SQL_NOTES=@@SQL_NOTES, SQL_NOTES=0 */;

--
-- Current Database: `sms_db`
--

/*!40000 DROP DATABASE IF EXISTS `sms_db`*/;

CREATE DATABASE /*!32312 IF NOT EXISTS*/ `sms_db` /*!40100 DEFAULT CHARACTER SET utf8mb4 COLLATE utf8mb4_unicode_ci */;

USE `sms_db`;

--
-- Table structure for table `class`
--

DROP TABLE IF EXISTS `class`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
 SET character_set_client = utf8mb4 ;
CREATE TABLE `class` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT COMMENT '班级ID',
  `class_name` varchar(50) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT '班级名称, 如 软件2101',
  `grade` varchar(20) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT '年级, 如 2021级',
  `major` varchar(50) COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '' COMMENT '专业',
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_class_name` (`class_name`)
) ENGINE=InnoDB AUTO_INCREMENT=7 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='班级表';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `class`
--

LOCK TABLES `class` WRITE;
/*!40000 ALTER TABLE `class` DISABLE KEYS */;
INSERT INTO `class` VALUES (1,'软件2101','2021级','软件工程'),(2,'软件2102','2021级','软件工程'),(3,'软件2103','2021级','软件工程'),(4,'软件2104','2021级','软件工程'),(5,'软件2201','2022级','软件工程'),(6,'软件2301','2023级','软件工程');
/*!40000 ALTER TABLE `class` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `course`
--

DROP TABLE IF EXISTS `course`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
 SET character_set_client = utf8mb4 ;
CREATE TABLE `course` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT COMMENT '课程ID',
  `course_no` varchar(20) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT '课程编号',
  `course_name` varchar(60) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT '课程名称',
  `credit` decimal(3,1) NOT NULL DEFAULT '2.0' COMMENT '学分',
  `hours` int(10) unsigned NOT NULL DEFAULT '32' COMMENT '学时',
  `teacher_id` int(10) unsigned DEFAULT NULL COMMENT '授课教师',
  `semester` varchar(20) COLLATE utf8mb4_unicode_ci DEFAULT '' COMMENT '开课学期, 如 2026-2027-1',
  `enrolled_count` int(10) unsigned NOT NULL DEFAULT '0' COMMENT '选课人数, 由触发器自动维护',
  `capacity` int(10) unsigned NOT NULL DEFAULT '30' COMMENT '课程容量(最大选课人数)',
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_course_no` (`course_no`),
  KEY `fk_course_teacher` (`teacher_id`),
  CONSTRAINT `fk_course_teacher` FOREIGN KEY (`teacher_id`) REFERENCES `teacher` (`id`) ON DELETE SET NULL ON UPDATE CASCADE
) ENGINE=InnoDB AUTO_INCREMENT=9 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='课程表';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `course`
--

LOCK TABLES `course` WRITE;
/*!40000 ALTER TABLE `course` DISABLE KEYS */;
INSERT INTO `course` VALUES (1,'C001','C++程序设计',4.0,64,1,'2026-2027-1',22,30),(2,'C002','数据库原理',3.5,56,2,'2026-2027-1',21,30),(3,'C003','Python程序设计',3.0,48,1,'2026-2027-1',20,20),(4,'C004','高等数学',5.0,80,2,'2026-2027-1',20,20),(5,'C005','Java程序设计',4.0,64,1,'2026-2027-1',10,10),(6,'C006','数据结构',3.5,56,2,'2026-2027-1',10,10),(8,'C007','测试',2.0,32,1,'2026-2027-1',1,1);
/*!40000 ALTER TABLE `course` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `score`
--

DROP TABLE IF EXISTS `score`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
 SET character_set_client = utf8mb4 ;
CREATE TABLE `score` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT COMMENT '成绩ID',
  `student_id` int(10) unsigned NOT NULL COMMENT '学生',
  `course_id` int(10) unsigned NOT NULL COMMENT '课程',
  `exam_type` enum('期中','期末','补考') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '期末' COMMENT '考试类型',
  `score_value` decimal(5,1) DEFAULT NULL COMMENT '成绩, NULL=未录入',
  `exam_date` date DEFAULT NULL COMMENT '考试日期',
  `remark` varchar(100) COLLATE utf8mb4_unicode_ci DEFAULT '' COMMENT '备注',
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_score` (`student_id`,`course_id`,`exam_type`),
  KEY `fk_score_course` (`course_id`),
  CONSTRAINT `fk_score_course` FOREIGN KEY (`course_id`) REFERENCES `course` (`id`) ON DELETE CASCADE ON UPDATE CASCADE,
  CONSTRAINT `fk_score_student` FOREIGN KEY (`student_id`) REFERENCES `student` (`id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB AUTO_INCREMENT=137 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='成绩表';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `score`
--

LOCK TABLES `score` WRITE;
/*!40000 ALTER TABLE `score` DISABLE KEYS */;
INSERT INTO `score` VALUES (1,1,1,'期末',88.5,'2027-01-10',''),(2,1,2,'期末',92.0,'2027-01-12',''),(3,2,1,'期末',76.0,'2027-01-10',''),(4,2,2,'期末',76.6,'2027-01-13',''),(5,2,3,'期末',76.3,'2027-01-14',''),(6,3,2,'期末',76.9,'2027-01-15',''),(7,3,3,'期末',85.0,'2027-01-10',''),(8,3,4,'期末',76.7,'2027-01-10',''),(9,4,1,'期末',63.0,'2027-01-10',''),(10,4,4,'期末',81.3,'2027-01-10',''),(11,5,1,'期末',75.3,'2027-01-10',''),(12,5,2,'期末',75.8,'2027-01-10',''),(13,6,2,'期末',79.2,'2027-01-10',''),(14,6,3,'期末',80.3,'2027-01-10',''),(15,7,3,'期末',89.6,'2027-01-10',''),(16,7,4,'期末',84.6,'2027-01-10',''),(17,8,1,'期末',79.1,'2027-01-10',''),(18,8,4,'期末',70.6,'2027-01-10',''),(19,9,1,'期末',67.9,'2027-01-10',''),(20,9,2,'期末',80.5,'2027-01-10',''),(21,10,2,'期末',91.1,'2027-01-10',''),(22,10,3,'期末',78.4,'2027-01-10',''),(23,11,3,'期末',76.9,'2027-01-10',''),(24,11,4,'期末',83.3,'2027-01-10',''),(25,12,1,'期末',63.5,'2027-01-10',''),(26,12,4,'期末',74.9,'2027-01-10',''),(27,13,1,'期末',82.9,'2027-01-10',''),(28,13,2,'期末',86.7,'2027-01-10',''),(29,14,2,'期末',75.6,'2027-01-10',''),(30,14,3,'期末',81.8,'2027-01-10',''),(31,15,3,'期末',80.5,'2027-01-10',''),(32,15,4,'期末',85.8,'2027-01-10',''),(33,16,1,'期末',66.9,'2027-01-10',''),(34,16,4,'期末',83.7,'2027-01-10',''),(35,17,1,'期末',62.9,'2027-01-10',''),(36,17,2,'期末',51.8,'2027-01-10',''),(37,18,2,'期末',71.9,'2027-01-10',''),(38,18,3,'期末',68.8,'2027-01-10',''),(39,19,3,'期末',86.8,'2027-01-10',''),(40,19,4,'期末',84.6,'2027-01-10',''),(41,20,1,'期末',65.8,'2027-01-10',''),(42,20,4,'期末',86.5,'2027-01-10',''),(43,21,1,'期末',68.0,'2027-01-10',''),(44,21,2,'期末',77.1,'2027-01-10',''),(45,22,2,'期末',75.1,'2027-01-10',''),(46,22,3,'期末',79.1,'2027-01-10',''),(47,23,3,'期末',86.2,'2027-01-10',''),(48,23,4,'期末',84.4,'2027-01-10',''),(49,24,1,'期末',81.5,'2027-01-10',''),(50,24,4,'期末',84.5,'2027-01-10',''),(51,25,1,'期末',82.8,'2027-01-10',''),(52,25,2,'期末',71.7,'2027-01-10',''),(53,26,2,'期末',70.8,'2027-01-10',''),(54,26,3,'期末',73.3,'2027-01-10',''),(55,27,3,'期末',83.0,'2027-01-10',''),(56,27,4,'期末',75.5,'2027-01-10',''),(57,28,1,'期末',98.0,'2027-01-10',''),(58,28,4,'期末',69.8,'2027-01-10',''),(59,29,1,'期末',67.0,'2027-01-10',''),(60,29,2,'期末',85.7,'2027-01-10',''),(61,30,2,'期末',92.2,'2027-01-10',''),(62,30,3,'期末',83.1,'2027-01-10',''),(63,31,3,'期末',86.4,'2027-01-10',''),(64,31,4,'期末',92.3,'2027-01-10',''),(65,32,1,'期末',77.1,'2027-01-10',''),(66,32,4,'期末',63.8,'2027-01-10',''),(67,33,1,'期末',72.7,'2027-01-10',''),(68,33,2,'期末',87.5,'2027-01-10',''),(69,34,2,'期末',63.6,'2027-01-10',''),(70,34,3,'期末',78.3,'2027-01-10',''),(71,35,3,'期末',80.5,'2027-01-10',''),(72,35,4,'期末',74.8,'2027-01-10',''),(73,36,1,'期末',85.2,'2027-01-10',''),(74,36,4,'期末',83.8,'2027-01-10',''),(75,37,1,'期末',98.0,'2027-01-10',''),(76,37,2,'期末',84.2,'2027-01-10',''),(77,38,2,'期末',71.9,'2027-01-10',''),(78,38,3,'期末',72.4,'2027-01-10',''),(79,39,3,'期末',69.7,'2027-01-10',''),(80,39,4,'期末',87.5,'2027-01-10',''),(81,40,1,'期末',72.3,'2027-01-10',''),(82,40,4,'期末',77.3,'2027-01-10',''),(83,41,5,'期末',85.5,'2027-01-10',''),(84,42,5,'期末',70.8,'2027-01-10',''),(85,43,5,'期末',75.1,'2027-01-10',''),(86,44,5,'期末',59.6,'2027-01-10',''),(87,45,5,'期末',67.2,'2027-01-10',''),(88,46,5,'期末',72.3,'2027-01-10',''),(89,47,5,'期末',82.2,'2027-01-10',''),(90,48,5,'期末',89.9,'2027-01-10',''),(91,49,5,'期末',77.8,'2027-01-10',''),(92,50,5,'期末',80.6,'2027-01-10',''),(93,51,6,'期末',79.7,'2027-01-10',''),(94,52,6,'期末',88.8,'2027-01-10',''),(95,53,6,'期末',86.9,'2027-01-10',''),(96,54,6,'期末',80.7,'2027-01-10',''),(97,55,6,'期末',67.9,'2027-01-10',''),(98,56,6,'期末',87.0,'2027-01-10',''),(99,57,6,'期末',81.8,'2027-01-10',''),(100,58,6,'期末',90.3,'2027-01-10',''),(101,59,6,'期末',77.7,'2027-01-10',''),(102,60,6,'期末',97.5,'2027-01-10',''),(134,3,1,'期末',8.0,'2026-11-27',''),(136,1,8,'期末',NULL,NULL,'');
/*!40000 ALTER TABLE `score` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `student`
--

DROP TABLE IF EXISTS `student`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
 SET character_set_client = utf8mb4 ;
CREATE TABLE `student` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT COMMENT '学生ID',
  `student_no` varchar(20) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT '学号',
  `name` varchar(30) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT '姓名',
  `gender` enum('男','女') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '男' COMMENT '性别',
  `class_id` int(10) unsigned DEFAULT NULL COMMENT '所属班级',
  `phone` varchar(20) COLLATE utf8mb4_unicode_ci DEFAULT '' COMMENT '电话',
  `enrollment_date` date DEFAULT NULL COMMENT '入学日期',
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_student_no` (`student_no`),
  KEY `fk_student_class` (`class_id`),
  CONSTRAINT `fk_student_class` FOREIGN KEY (`class_id`) REFERENCES `class` (`id`) ON DELETE SET NULL ON UPDATE CASCADE
) ENGINE=InnoDB AUTO_INCREMENT=61 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='学生表';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `student`
--

LOCK TABLES `student` WRITE;
/*!40000 ALTER TABLE `student` DISABLE KEYS */;
INSERT INTO `student` VALUES (1,'2021001','王小明','男',1,'13900000001','2021-09-01'),(2,'2021002','刘芳','女',1,'13900000002','2021-09-01'),(3,'2021003','陈强','男',2,'13900000003','2021-09-01'),(4,'2021004','赵磊','男',1,'13900001004','2021-09-01'),(5,'2021005','孙丽','女',1,'13900001005','2021-09-01'),(6,'2021006','周涛','男',1,'13900001006','2021-09-01'),(7,'2021007','吴静','女',1,'13900001007','2021-09-01'),(8,'2021008','郑阳','男',1,'13900001008','2021-09-01'),(9,'2021009','冯雪','女',1,'13900001009','2021-09-01'),(10,'2021010','许晨','男',1,'13900001010','2021-09-01'),(11,'2021011','何丹','女',1,'13900001011','2021-09-01'),(12,'2021012','张军','男',2,'13900001012','2021-09-01'),(13,'2021013','王梅','女',2,'13900001013','2021-09-01'),(14,'2021014','李鹏','男',2,'13900001014','2021-09-01'),(15,'2021015','张丽','女',2,'13900001015','2021-09-01'),(16,'2021016','刘洋','男',2,'13900001016','2021-09-01'),(17,'2021017','杨帆','男',2,'13900001017','2021-09-01'),(18,'2021018','黄婷','女',2,'13900001018','2021-09-01'),(19,'2021019','徐杰','男',2,'13900001019','2021-09-01'),(20,'2021020','朱琳','女',2,'13900001020','2021-09-01'),(21,'2021021','胡俊','男',3,'13900001021','2021-09-01'),(22,'2021022','高婷','女',3,'13900001022','2021-09-01'),(23,'2021023','林峰','男',3,'13900001023','2021-09-01'),(24,'2021024','罗娜','女',3,'13900001024','2021-09-01'),(25,'2021025','宋波','男',3,'13900001025','2021-09-01'),(26,'2021026','谢颖','女',3,'13900001026','2021-09-01'),(27,'2021027','唐浩','男',3,'13900001027','2021-09-01'),(28,'2021028','韩雪','女',3,'13900001028','2021-09-01'),(29,'2021029','曹阳','男',3,'13900001029','2021-09-01'),(30,'2021030','袁琴','女',3,'13900001030','2021-09-01'),(31,'2021031','邓超','男',4,'13900001031','2021-09-01'),(32,'2021032','许薇','女',4,'13900001032','2021-09-01'),(33,'2021033','傅强','男',4,'13900001033','2021-09-01'),(34,'2021034','沈燕','女',4,'13900001034','2021-09-01'),(35,'2021035','曾涛','男',4,'13900001035','2021-09-01'),(36,'2021036','彭静','女',4,'13900001036','2021-09-01'),(37,'2021037','吕明','男',4,'13900001037','2021-09-01'),(38,'2021038','苏芳','女',4,'13900001038','2021-09-01'),(39,'2021039','卢伟','男',4,'13900001039','2021-09-01'),(40,'2021040','蒋敏','女',4,'13900001040','2021-09-01'),(41,'2022001','马超','男',5,'13700002001','2022-09-01'),(42,'2022002','郭鑫','女',5,'13700002002','2022-09-01'),(43,'2022003','唐晨','男',5,'13700002003','2022-09-01'),(44,'2022004','韩磊','男',5,'13700002004','2022-09-01'),(45,'2022005','曹颖','女',5,'13700002005','2022-09-01'),(46,'2022006','严浩','男',5,'13700002006','2022-09-01'),(47,'2022007','华倩','女',5,'13700002007','2022-09-01'),(48,'2022008','金鹏','男',5,'13700002008','2022-09-01'),(49,'2022009','魏娜','女',5,'13700002009','2022-09-01'),(50,'2022010','陶健','男',5,'13700002010','2022-09-01'),(51,'2023001','梁雪','女',6,'13700003001','2023-09-01'),(52,'2023002','宋洋','男',6,'13700003002','2023-09-01'),(53,'2023003','潘婷','女',6,'13700003003','2023-09-01'),(54,'2023004','杜鹏','男',6,'13700003004','2023-09-01'),(55,'2023005','夏露','女',6,'13700003005','2023-09-01'),(56,'2023006','章涵','男',6,'13700003006','2023-09-01'),(57,'2023007','方圆','女',6,'13700003007','2023-09-01'),(58,'2023008','崔健','男',6,'13700003008','2023-09-01'),(59,'2023009','钟灵','女',6,'13700003009','2023-09-01'),(60,'2023010','尹航','男',6,'13700003010','2023-09-01');
/*!40000 ALTER TABLE `student` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `student_course`
--

DROP TABLE IF EXISTS `student_course`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
 SET character_set_client = utf8mb4 ;
CREATE TABLE `student_course` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT COMMENT '选课ID',
  `student_id` int(10) unsigned NOT NULL COMMENT '学生',
  `course_id` int(10) unsigned NOT NULL COMMENT '课程',
  `select_date` date NOT NULL COMMENT '选课日期',
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_student_course` (`student_id`,`course_id`),
  KEY `fk_sc_course` (`course_id`),
  CONSTRAINT `fk_sc_course` FOREIGN KEY (`course_id`) REFERENCES `course` (`id`) ON DELETE CASCADE ON UPDATE CASCADE,
  CONSTRAINT `fk_sc_student` FOREIGN KEY (`student_id`) REFERENCES `student` (`id`) ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB AUTO_INCREMENT=115 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='学生选课关联表';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `student_course`
--

LOCK TABLES `student_course` WRITE;
/*!40000 ALTER TABLE `student_course` DISABLE KEYS */;
INSERT INTO `student_course` VALUES (1,1,1,'2026-09-05'),(2,1,2,'2026-09-05'),(3,2,1,'2026-09-05'),(4,3,2,'2026-09-05'),(7,2,2,'2026-09-05'),(8,2,3,'2026-09-05'),(9,3,3,'2026-09-05'),(10,3,4,'2026-09-05'),(11,4,4,'2026-09-05'),(12,4,1,'2026-09-05'),(13,5,1,'2026-09-05'),(14,5,2,'2026-09-05'),(15,6,2,'2026-09-05'),(16,6,3,'2026-09-05'),(17,7,3,'2026-09-05'),(18,7,4,'2026-09-05'),(19,8,4,'2026-09-05'),(20,8,1,'2026-09-05'),(21,9,1,'2026-09-05'),(22,9,2,'2026-09-05'),(23,10,2,'2026-09-05'),(24,10,3,'2026-09-05'),(25,11,3,'2026-09-05'),(26,11,4,'2026-09-05'),(27,12,4,'2026-09-05'),(28,12,1,'2026-09-05'),(29,13,1,'2026-09-05'),(30,13,2,'2026-09-05'),(31,14,2,'2026-09-05'),(32,14,3,'2026-09-05'),(33,15,3,'2026-09-05'),(34,15,4,'2026-09-05'),(35,16,4,'2026-09-05'),(36,16,1,'2026-09-05'),(37,17,1,'2026-09-05'),(38,17,2,'2026-09-05'),(39,18,2,'2026-09-05'),(40,18,3,'2026-09-05'),(41,19,3,'2026-09-05'),(42,19,4,'2026-09-05'),(43,20,4,'2026-09-05'),(44,20,1,'2026-09-05'),(45,21,1,'2026-09-05'),(46,21,2,'2026-09-05'),(47,22,2,'2026-09-05'),(48,22,3,'2026-09-05'),(49,23,3,'2026-09-05'),(50,23,4,'2026-09-05'),(51,24,4,'2026-09-05'),(52,24,1,'2026-09-05'),(53,25,1,'2026-09-05'),(54,25,2,'2026-09-05'),(55,26,2,'2026-09-05'),(56,26,3,'2026-09-05'),(57,27,3,'2026-09-05'),(58,27,4,'2026-09-05'),(59,28,4,'2026-09-05'),(60,28,1,'2026-09-05'),(61,29,1,'2026-09-05'),(62,29,2,'2026-09-05'),(63,30,2,'2026-09-05'),(64,30,3,'2026-09-05'),(65,31,3,'2026-09-05'),(66,31,4,'2026-09-05'),(67,32,4,'2026-09-05'),(68,32,1,'2026-09-05'),(69,33,1,'2026-09-05'),(70,33,2,'2026-09-05'),(71,34,2,'2026-09-05'),(72,34,3,'2026-09-05'),(73,35,3,'2026-09-05'),(74,35,4,'2026-09-05'),(75,36,4,'2026-09-05'),(76,36,1,'2026-09-05'),(77,37,1,'2026-09-05'),(78,37,2,'2026-09-05'),(79,38,2,'2026-09-05'),(80,38,3,'2026-09-05'),(81,39,3,'2026-09-05'),(82,39,4,'2026-09-05'),(83,40,4,'2026-09-05'),(84,40,1,'2026-09-05'),(86,41,5,'2026-09-05'),(87,42,5,'2026-09-05'),(88,43,5,'2026-09-05'),(89,44,5,'2026-09-05'),(90,45,5,'2026-09-05'),(91,46,5,'2026-09-05'),(92,47,5,'2026-09-05'),(93,48,5,'2026-09-05'),(94,49,5,'2026-09-05'),(95,50,5,'2026-09-05'),(96,51,6,'2026-09-05'),(97,52,6,'2026-09-05'),(98,53,6,'2026-09-05'),(99,54,6,'2026-09-05'),(100,55,6,'2026-09-05'),(101,56,6,'2026-09-05'),(102,57,6,'2026-09-05'),(103,58,6,'2026-09-05'),(104,59,6,'2026-09-05'),(105,60,6,'2026-09-05'),(112,3,1,'2026-11-27'),(114,1,8,'2026-11-28');
/*!40000 ALTER TABLE `student_course` ENABLE KEYS */;
UNLOCK TABLES;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
/*!50003 CREATE*/ /*!50017 DEFINER=`root`@`localhost`*/ /*!50003 TRIGGER `trg_sc_insert` AFTER INSERT ON `student_course` FOR EACH ROW BEGIN
    UPDATE course SET enrolled_count = enrolled_count + 1 WHERE id = NEW.course_id;
    INSERT IGNORE INTO score (student_id, course_id, exam_type, score_value)
    VALUES (NEW.student_id, NEW.course_id, '期末', NULL);
END */;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
/*!50003 CREATE*/ /*!50017 DEFINER=`root`@`localhost`*/ /*!50003 TRIGGER `trg_sc_update` AFTER UPDATE ON `student_course` FOR EACH ROW BEGIN UPDATE course SET enrolled_count = enrolled_count - 1 WHERE id = OLD.course_id; UPDATE course SET enrolled_count = enrolled_count + 1 WHERE id = NEW.course_id; END */;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;
/*!50003 SET @saved_cs_client      = @@character_set_client */ ;
/*!50003 SET @saved_cs_results     = @@character_set_results */ ;
/*!50003 SET @saved_col_connection = @@collation_connection */ ;
/*!50003 SET character_set_client  = utf8mb4 */ ;
/*!50003 SET character_set_results = utf8mb4 */ ;
/*!50003 SET collation_connection  = utf8mb4_0900_ai_ci */ ;
/*!50003 SET @saved_sql_mode       = @@sql_mode */ ;
/*!50003 SET sql_mode              = 'ONLY_FULL_GROUP_BY,STRICT_TRANS_TABLES,NO_ZERO_IN_DATE,NO_ZERO_DATE,ERROR_FOR_DIVISION_BY_ZERO,NO_ENGINE_SUBSTITUTION' */ ;
DELIMITER ;;
/*!50003 CREATE*/ /*!50017 DEFINER=`root`@`localhost`*/ /*!50003 TRIGGER `trg_sc_delete` AFTER DELETE ON `student_course` FOR EACH ROW BEGIN
    UPDATE course SET enrolled_count = enrolled_count - 1 WHERE id = OLD.course_id;
    DELETE FROM score WHERE student_id = OLD.student_id AND course_id = OLD.course_id;
END */;;
DELIMITER ;
/*!50003 SET sql_mode              = @saved_sql_mode */ ;
/*!50003 SET character_set_client  = @saved_cs_client */ ;
/*!50003 SET character_set_results = @saved_cs_results */ ;
/*!50003 SET collation_connection  = @saved_col_connection */ ;

--
-- Table structure for table `sys_user`
--

DROP TABLE IF EXISTS `sys_user`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
 SET character_set_client = utf8mb4 ;
CREATE TABLE `sys_user` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT COMMENT '用户ID',
  `username` varchar(30) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT '登录名',
  `password` char(64) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT 'SHA256后的密码',
  `real_name` varchar(30) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT '真实姓名',
  `role` enum('admin','teacher','student') COLLATE utf8mb4_unicode_ci NOT NULL COMMENT '角色',
  `ref_id` int(10) unsigned DEFAULT NULL COMMENT '对应 student.id 或 teacher.id, admin 为 NULL',
  `status` tinyint(3) unsigned NOT NULL DEFAULT '1' COMMENT '1启用 0禁用',
  `created_at` datetime NOT NULL DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_username` (`username`)
) ENGINE=InnoDB AUTO_INCREMENT=68 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='系统用户表';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `sys_user`
--

LOCK TABLES `sys_user` WRITE;
/*!40000 ALTER TABLE `sys_user` DISABLE KEYS */;
INSERT INTO `sys_user` VALUES (1,'admin','240be518fabd2724ddb6f04eeb1da5967448d7e831c08c8fa822809f74c720a9','系统管理员','admin',NULL,1,'2026-11-25 15:54:02'),(2,'teacher','cde383eee8ee7a4400adf7a15f716f179a2eb97646b37e089eb8d6d04e663416','张伟','teacher',1,1,'2026-11-25 15:54:02'),(4,'2021001','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','王小明','student',1,1,'2026-11-27 17:33:43'),(5,'2021002','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','刘芳','student',2,1,'2026-11-27 17:33:43'),(6,'2021003','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','陈强','student',3,1,'2026-11-27 17:33:43'),(7,'2021004','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','赵磊','student',4,1,'2026-11-27 17:33:43'),(8,'2021005','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','孙丽','student',5,1,'2026-11-27 17:33:43'),(9,'2021006','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','周涛','student',6,1,'2026-11-27 17:33:43'),(10,'2021007','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','吴静','student',7,1,'2026-11-27 17:33:43'),(11,'2021008','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','郑阳','student',8,1,'2026-11-27 17:33:43'),(12,'2021009','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','冯雪','student',9,1,'2026-11-27 17:33:43'),(13,'2021010','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','许晨','student',10,1,'2026-11-27 17:33:43'),(14,'2021011','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','何丹','student',11,1,'2026-11-27 17:33:43'),(15,'2021012','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','张军','student',12,1,'2026-11-27 17:33:43'),(16,'2021013','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','王梅','student',13,1,'2026-11-27 17:33:43'),(17,'2021014','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','李鹏','student',14,1,'2026-11-27 17:33:43'),(18,'2021015','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','张丽','student',15,1,'2026-11-27 17:33:43'),(19,'2021016','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','刘洋','student',16,1,'2026-11-27 17:33:43'),(20,'2021017','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','杨帆','student',17,1,'2026-11-27 17:33:43'),(21,'2021018','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','黄婷','student',18,1,'2026-11-27 17:33:43'),(22,'2021019','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','徐杰','student',19,1,'2026-11-27 17:33:43'),(23,'2021020','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','朱琳','student',20,1,'2026-11-27 17:33:43'),(24,'2021021','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','胡俊','student',21,1,'2026-11-27 17:33:43'),(25,'2021022','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','高婷','student',22,1,'2026-11-27 17:33:43'),(26,'2021023','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','林峰','student',23,1,'2026-11-27 17:33:43'),(27,'2021024','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','罗娜','student',24,1,'2026-11-27 17:33:43'),(28,'2021025','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','宋波','student',25,1,'2026-11-27 17:33:43'),(29,'2021026','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','谢颖','student',26,1,'2026-11-27 17:33:43'),(30,'2021027','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','唐浩','student',27,1,'2026-11-27 17:33:43'),(31,'2021028','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','韩雪','student',28,1,'2026-11-27 17:33:43'),(32,'2021029','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','曹阳','student',29,1,'2026-11-27 17:33:43'),(33,'2021030','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','袁琴','student',30,1,'2026-11-27 17:33:43'),(34,'2021031','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','邓超','student',31,1,'2026-11-27 17:33:43'),(35,'2021032','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','许薇','student',32,1,'2026-11-27 17:33:43'),(36,'2021033','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','傅强','student',33,1,'2026-11-27 17:33:43'),(37,'2021034','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','沈燕','student',34,1,'2026-11-27 17:33:43'),(38,'2021035','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','曾涛','student',35,1,'2026-11-27 17:33:43'),(39,'2021036','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','彭静','student',36,1,'2026-11-27 17:33:43'),(40,'2021037','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','吕明','student',37,1,'2026-11-27 17:33:43'),(41,'2021038','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','苏芳','student',38,1,'2026-11-27 17:33:43'),(42,'2021039','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','卢伟','student',39,1,'2026-11-27 17:33:43'),(43,'2021040','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','蒋敏','student',40,1,'2026-11-27 17:33:43'),(44,'2022001','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','马超','student',41,1,'2026-11-27 17:33:43'),(45,'2022002','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','郭鑫','student',42,1,'2026-11-27 17:33:43'),(46,'2022003','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','唐晨','student',43,1,'2026-11-27 17:33:43'),(47,'2022004','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','韩磊','student',44,1,'2026-11-27 17:33:43'),(48,'2022005','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','曹颖','student',45,1,'2026-11-27 17:33:43'),(49,'2022006','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','严浩','student',46,1,'2026-11-27 17:33:43'),(50,'2022007','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','华倩','student',47,1,'2026-11-27 17:33:43'),(51,'2022008','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','金鹏','student',48,1,'2026-11-27 17:33:43'),(52,'2022009','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','魏娜','student',49,1,'2026-11-27 17:33:43'),(53,'2022010','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','陶健','student',50,1,'2026-11-27 17:33:43'),(54,'2023001','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','梁雪','student',51,1,'2026-11-27 17:33:43'),(55,'2023002','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','宋洋','student',52,1,'2026-11-27 17:33:43'),(56,'2023003','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','潘婷','student',53,1,'2026-11-27 17:33:43'),(57,'2023004','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','杜鹏','student',54,1,'2026-11-27 17:33:43'),(58,'2023005','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','夏露','student',55,1,'2026-11-27 17:33:43'),(59,'2023006','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','章涵','student',56,1,'2026-11-27 17:33:43'),(60,'2023007','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','方圆','student',57,1,'2026-11-27 17:33:43'),(61,'2023008','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','崔健','student',58,1,'2026-11-27 17:33:43'),(62,'2023009','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','钟灵','student',59,1,'2026-11-27 17:33:43'),(63,'2023010','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','尹航','student',60,1,'2026-11-27 17:33:43'),(67,'T002','8d969eef6ecad3c29a3a629280e686cf0c3f5d5a86aff3ca12020c923adc6c92','李秀英','teacher',2,1,'2026-11-27 18:22:46');
/*!40000 ALTER TABLE `sys_user` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Table structure for table `teacher`
--

DROP TABLE IF EXISTS `teacher`;
/*!40101 SET @saved_cs_client     = @@character_set_client */;
 SET character_set_client = utf8mb4 ;
CREATE TABLE `teacher` (
  `id` int(10) unsigned NOT NULL AUTO_INCREMENT COMMENT '教师ID',
  `teacher_no` varchar(20) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT '工号',
  `name` varchar(30) COLLATE utf8mb4_unicode_ci NOT NULL COMMENT '姓名',
  `gender` enum('男','女') COLLATE utf8mb4_unicode_ci NOT NULL DEFAULT '男' COMMENT '性别',
  `title` varchar(30) COLLATE utf8mb4_unicode_ci DEFAULT '' COMMENT '职称, 如 副教授',
  `phone` varchar(20) COLLATE utf8mb4_unicode_ci DEFAULT '' COMMENT '电话',
  PRIMARY KEY (`id`),
  UNIQUE KEY `uk_teacher_no` (`teacher_no`)
) ENGINE=InnoDB AUTO_INCREMENT=3 DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci COMMENT='教师表';
/*!40101 SET character_set_client = @saved_cs_client */;

--
-- Dumping data for table `teacher`
--

LOCK TABLES `teacher` WRITE;
/*!40000 ALTER TABLE `teacher` DISABLE KEYS */;
INSERT INTO `teacher` VALUES (1,'T001','张伟','男','教授','13800000001'),(2,'T002','李秀英','女','副教授','13800000002');
/*!40000 ALTER TABLE `teacher` ENABLE KEYS */;
UNLOCK TABLES;

--
-- Dumping routines for database 'sms_db'
--
/*!40103 SET TIME_ZONE=@OLD_TIME_ZONE */;

/*!40101 SET SQL_MODE=@OLD_SQL_MODE */;
/*!40014 SET FOREIGN_KEY_CHECKS=@OLD_FOREIGN_KEY_CHECKS */;
/*!40014 SET UNIQUE_CHECKS=@OLD_UNIQUE_CHECKS */;
/*!40101 SET CHARACTER_SET_CLIENT=@OLD_CHARACTER_SET_CLIENT */;
/*!40101 SET CHARACTER_SET_RESULTS=@OLD_CHARACTER_SET_RESULTS */;
/*!40101 SET COLLATION_CONNECTION=@OLD_COLLATION_CONNECTION */;
/*!40111 SET SQL_NOTES=@OLD_SQL_NOTES */;

-- Dump completed on 2026-11-28 10:52:40
