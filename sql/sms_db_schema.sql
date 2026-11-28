-- =============================================================
-- 学生成绩管理系统 数据库初始化脚本
-- 数据库: sms_db  字符集: utf8mb4
-- 角色: admin(管理员) / teacher(教师) / student(学生)
-- 说明: sys_user.password 存 SHA2(明文, 256) 十六进制,
--       Qt 登录时用 QCryptographicHash::hash(pwd, Sha256) 比对
-- =============================================================

CREATE DATABASE IF NOT EXISTS sms_db
    DEFAULT CHARACTER SET utf8mb4
    COLLATE utf8mb4_unicode_ci;

USE sms_db;

-- -------------------------------------------------------------
-- 1. 班级表
-- -------------------------------------------------------------
CREATE TABLE IF NOT EXISTS class (
    id          INT UNSIGNED AUTO_INCREMENT COMMENT '班级ID',
    class_name  VARCHAR(50)  NOT NULL COMMENT '班级名称, 如 软件2101',
    grade       VARCHAR(20)  NOT NULL COMMENT '年级, 如 2021级',
    major       VARCHAR(50)  NOT NULL DEFAULT '' COMMENT '专业',
    PRIMARY KEY (id),
    UNIQUE KEY uk_class_name (class_name)
) ENGINE=InnoDB COMMENT='班级表';

-- -------------------------------------------------------------
-- 2. 学生表
-- -------------------------------------------------------------
CREATE TABLE IF NOT EXISTS student (
    id              INT UNSIGNED AUTO_INCREMENT COMMENT '学生ID',
    student_no      VARCHAR(20)  NOT NULL COMMENT '学号',
    name            VARCHAR(30)  NOT NULL COMMENT '姓名',
    gender          ENUM('男','女') NOT NULL DEFAULT '男' COMMENT '性别',
    class_id        INT UNSIGNED COMMENT '所属班级',
    phone           VARCHAR(20)  DEFAULT '' COMMENT '电话',
    enrollment_date DATE COMMENT '入学日期',
    PRIMARY KEY (id),
    UNIQUE KEY uk_student_no (student_no),
    CONSTRAINT fk_student_class FOREIGN KEY (class_id) REFERENCES class (id)
        ON DELETE SET NULL ON UPDATE CASCADE
) ENGINE=InnoDB COMMENT='学生表';

-- -------------------------------------------------------------
-- 3. 教师表
-- -------------------------------------------------------------
CREATE TABLE IF NOT EXISTS teacher (
    id         INT UNSIGNED AUTO_INCREMENT COMMENT '教师ID',
    teacher_no VARCHAR(20)  NOT NULL COMMENT '工号',
    name       VARCHAR(30)  NOT NULL COMMENT '姓名',
    gender     ENUM('男','女') NOT NULL DEFAULT '男' COMMENT '性别',
    title      VARCHAR(30)  DEFAULT '' COMMENT '职称, 如 副教授',
    phone      VARCHAR(20)  DEFAULT '' COMMENT '电话',
    PRIMARY KEY (id),
    UNIQUE KEY uk_teacher_no (teacher_no)
) ENGINE=InnoDB COMMENT='教师表';

-- -------------------------------------------------------------
-- 4. 课程表
-- -------------------------------------------------------------
CREATE TABLE IF NOT EXISTS course (
    id          INT UNSIGNED AUTO_INCREMENT COMMENT '课程ID',
    course_no   VARCHAR(20)  NOT NULL COMMENT '课程编号',
    course_name VARCHAR(60)  NOT NULL COMMENT '课程名称',
    credit      DECIMAL(3,1) NOT NULL DEFAULT 2.0 COMMENT '学分',
    hours       INT UNSIGNED NOT NULL DEFAULT 32 COMMENT '学时',
    teacher_id  INT UNSIGNED COMMENT '授课教师',
    semester    VARCHAR(20)  DEFAULT '' COMMENT '开课学期, 如 2026-2027-1',
    enrolled_count INT UNSIGNED NOT NULL DEFAULT 0 COMMENT '选课人数, 由触发器自动维护',
    capacity    INT UNSIGNED NOT NULL DEFAULT 30 COMMENT '课程容量(最大选课人数)',
    PRIMARY KEY (id),
    UNIQUE KEY uk_course_no (course_no),
    CONSTRAINT fk_course_teacher FOREIGN KEY (teacher_id) REFERENCES teacher (id)
        ON DELETE SET NULL ON UPDATE CASCADE
) ENGINE=InnoDB COMMENT='课程表';

-- -------------------------------------------------------------
-- 5. 选课关联表 (学生 <-> 课程)
-- -------------------------------------------------------------
CREATE TABLE IF NOT EXISTS student_course (
    id          INT UNSIGNED AUTO_INCREMENT COMMENT '选课ID',
    student_id  INT UNSIGNED NOT NULL COMMENT '学生',
    course_id   INT UNSIGNED NOT NULL COMMENT '课程',
    select_date DATE NOT NULL COMMENT '选课日期',
    PRIMARY KEY (id),
    UNIQUE KEY uk_student_course (student_id, course_id),
    CONSTRAINT fk_sc_student FOREIGN KEY (student_id) REFERENCES student (id)
        ON DELETE CASCADE ON UPDATE CASCADE,
    CONSTRAINT fk_sc_course FOREIGN KEY (course_id) REFERENCES course (id)
        ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB COMMENT='学生选课关联表';

-- 选课人数自动维护 + 成绩记录自动生成 (增/删/改选课记录时同步)
CREATE TRIGGER trg_sc_insert AFTER INSERT ON student_course
FOR EACH ROW
BEGIN
    UPDATE course SET enrolled_count = enrolled_count + 1 WHERE id = NEW.course_id;
    INSERT IGNORE INTO score (student_id, course_id, exam_type, score_value)
    VALUES (NEW.student_id, NEW.course_id, '期末', NULL);
END;

CREATE TRIGGER trg_sc_delete AFTER DELETE ON student_course
FOR EACH ROW
BEGIN
    UPDATE course SET enrolled_count = enrolled_count - 1 WHERE id = OLD.course_id;
    DELETE FROM score WHERE student_id = OLD.student_id AND course_id = OLD.course_id;
END;

CREATE TRIGGER trg_sc_update AFTER UPDATE ON student_course
FOR EACH ROW
BEGIN
    UPDATE course SET enrolled_count = enrolled_count - 1 WHERE id = OLD.course_id;
    UPDATE course SET enrolled_count = enrolled_count + 1 WHERE id = NEW.course_id;
END;

-- -------------------------------------------------------------
-- 6. 成绩表
-- -------------------------------------------------------------
CREATE TABLE IF NOT EXISTS score (
    id          INT UNSIGNED AUTO_INCREMENT COMMENT '成绩ID',
    student_id  INT UNSIGNED NOT NULL COMMENT '学生',
    course_id   INT UNSIGNED NOT NULL COMMENT '课程',
    exam_type   ENUM('期中','期末','补考') NOT NULL DEFAULT '期末' COMMENT '考试类型',
    score_value DECIMAL(5,1) COMMENT '成绩, NULL=未录入',
    exam_date   DATE COMMENT '考试日期',
    remark      VARCHAR(100) DEFAULT '' COMMENT '备注',
    PRIMARY KEY (id),
    UNIQUE KEY uk_score (student_id, course_id, exam_type),
    CONSTRAINT fk_score_student FOREIGN KEY (student_id) REFERENCES student (id)
        ON DELETE CASCADE ON UPDATE CASCADE,
    CONSTRAINT fk_score_course FOREIGN KEY (course_id) REFERENCES course (id)
        ON DELETE CASCADE ON UPDATE CASCADE
) ENGINE=InnoDB COMMENT='成绩表';

-- -------------------------------------------------------------
-- 7. 系统用户表 (登录 + 角色划分)
-- -------------------------------------------------------------
CREATE TABLE IF NOT EXISTS sys_user (
    id        INT UNSIGNED AUTO_INCREMENT COMMENT '用户ID',
    username  VARCHAR(30)  NOT NULL COMMENT '登录名',
    password  CHAR(64)     NOT NULL COMMENT 'SHA256后的密码',
    real_name VARCHAR(30)  NOT NULL COMMENT '真实姓名',
    role      ENUM('admin','teacher','student') NOT NULL COMMENT '角色',
    ref_id    INT UNSIGNED COMMENT '对应 student.id 或 teacher.id, admin 为 NULL',
    status    TINYINT UNSIGNED NOT NULL DEFAULT 1 COMMENT '1启用 0禁用',
    created_at DATETIME NOT NULL DEFAULT CURRENT_TIMESTAMP COMMENT '创建时间',
    PRIMARY KEY (id),
    UNIQUE KEY uk_username (username)
) ENGINE=InnoDB COMMENT='系统用户表';

-- =============================================================
-- 初始数据
-- =============================================================
INSERT INTO class (class_name, grade, major) VALUES
    ('软件2101', '2021级', '软件工程'),
    ('软件2102', '2021级', '软件工程');

INSERT INTO teacher (teacher_no, name, gender, title, phone) VALUES
    ('T001', '张伟',   '男', '教授',   '13800000001'),
    ('T002', '李秀英', '女', '副教授', '13800000002');

INSERT INTO student (student_no, name, gender, class_id, phone, enrollment_date) VALUES
    ('2021001', '王小明', '男', 1, '13900000001', '2021-09-01'),
    ('2021002', '刘芳',   '女', 1, '13900000002', '2021-09-01'),
    ('2021003', '陈强',   '男', 2, '13900000003', '2021-09-01');

INSERT INTO course (course_no, course_name, credit, hours, teacher_id, semester) VALUES
    ('C001', 'C++程序设计',     4.0, 64, 1, '2026-2027-1'),
    ('C002', '数据库原理',      3.5, 56, 2, '2026-2027-1');

INSERT INTO student_course (student_id, course_id, select_date) VALUES
    (1, 1, '2026-09-05'), (1, 2, '2026-09-05'),
    (2, 1, '2026-09-05'),
    (3, 2, '2026-09-05');

INSERT INTO score (student_id, course_id, exam_type, score_value, exam_date) VALUES
    (1, 1, '期末', 88.5, '2027-01-10'),
    (1, 2, '期末', 92.0, '2027-01-12'),
    (2, 1, '期末', 76.0, '2027-01-10');

-- 初始账号 (密码均先按 SHA256 存入)
-- admin    / admin123
-- teacher  / teacher123
-- student  / student123
INSERT INTO sys_user (username, password, real_name, role, ref_id, status) VALUES
    ('admin',
     SHA2('admin123', 256),    '系统管理员', 'admin',   NULL, 1),
    ('teacher',
     SHA2('teacher123', 256),  '张伟',       'teacher', 1,    1);

-- 学生账号: 用户名=学号, 密码统一 123456, 与 student.id 关联
INSERT IGNORE INTO sys_user (username, password, real_name, role, ref_id, status)
SELECT s.student_no, SHA2('123456', 256), s.name, 'student', s.id, 1
FROM student s;

-- 教师账号: 用户名=工号, 密码统一 123456, 与 teacher.id 关联
-- (种子里的 teacher 账号保留, 与工号账号功能等价)
INSERT IGNORE INTO sys_user (username, password, real_name, role, ref_id, status)
SELECT t.teacher_no, SHA2('123456', 256), t.name, 'teacher', t.id, 1
FROM teacher t;
