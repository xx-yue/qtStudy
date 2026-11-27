# -*- coding: utf-8 -*-
"""数据扩充: 课程+2、班级+2、学生扩到40人(每班10人)、选课分配,
   course.enrolled_count 列 + 触发器自动维护。幂等可重复执行。"""
import pymysql

conn = pymysql.connect(
    host="127.0.0.1", port=3306, user="root", password="o88o88",
    charset="utf8mb4", autocommit=True, database="sms_db",
)
cur = conn.cursor()


def table_has_column(table, column):
    cur.execute(
        "SELECT COUNT(*) FROM information_schema.COLUMNS "
        "WHERE TABLE_SCHEMA=DATABASE() AND TABLE_NAME=%s AND COLUMN_NAME=%s",
        (table, column),
    )
    return cur.fetchone()[0] > 0


def trigger_exists(name):
    cur.execute(
        "SELECT COUNT(*) FROM information_schema.TRIGGERS "
        "WHERE TRIGGER_SCHEMA=DATABASE() AND TRIGGER_NAME=%s", (name,))
    return cur.fetchone()[0] > 0


# ---------- 1. course 表加 enrolled_count 列 ----------
if not table_has_column("course", "enrolled_count"):
    cur.execute("ALTER TABLE course ADD COLUMN enrolled_count "
                "INT UNSIGNED NOT NULL DEFAULT 0 COMMENT '选课人数, 由触发器自动维护'")
    print("OK  course.enrolled_count 列已添加")
else:
    print("SKIP course.enrolled_count 列已存在")

# ---------- 2. 三个触发器 ----------
triggers = {
    "trg_sc_insert":
        "CREATE TRIGGER trg_sc_insert AFTER INSERT ON student_course FOR EACH ROW "
        "UPDATE course SET enrolled_count = enrolled_count + 1 WHERE id = NEW.course_id",
    "trg_sc_delete":
        "CREATE TRIGGER trg_sc_delete AFTER DELETE ON student_course FOR EACH ROW "
        "UPDATE course SET enrolled_count = enrolled_count - 1 WHERE id = OLD.course_id",
    "trg_sc_update":
        "CREATE TRIGGER trg_sc_update AFTER UPDATE ON student_course FOR EACH ROW "
        "BEGIN UPDATE course SET enrolled_count = enrolled_count - 1 WHERE id = OLD.course_id; "
        "UPDATE course SET enrolled_count = enrolled_count + 1 WHERE id = NEW.course_id; END",
}
for name, ddl in triggers.items():
    if not trigger_exists(name):
        cur.execute(f"DROP TRIGGER IF EXISTS {name}")
        cur.execute(ddl)
        print(f"OK  触发器 {name} 已创建")
    else:
        print(f"SKIP 触发器 {name} 已存在")

# ---------- 3. 班级 +2 ----------
cur.execute(
    "INSERT IGNORE INTO class (class_name, grade, major) VALUES "
    "('软件2103', '2021级', '软件工程'), ('软件2104', '2021级', '软件工程')")
print(f"OK  班级新增 {cur.rowcount} 条 (共 4 个班)")
cur.execute("SELECT id, class_name FROM class ORDER BY id")
class_ids = {name: cid for cid, name in cur.fetchall()}  # {'软件2101':1,...}

# ---------- 4. 课程 +2 ----------
cur.execute(
    "INSERT IGNORE INTO course (course_no, course_name, credit, hours, teacher_id, semester) VALUES "
    "('C003', 'Python程序设计', 3.0, 48, 1, '2026-2027-1'), "
    "('C004', '高等数学',       5.0, 80, 2, '2026-2027-1')")
print(f"OK  课程新增 {cur.rowcount} 条 (共 4 门课)")

# ---------- 5. 学生扩到 40 人, 每班 10 人 ----------
# 已有: 2021001王小明(1班) 2021002刘芳(1班) 2021003陈强(2班)
new_students = [  # (学号, 姓名, 性别, 班级名)
    ("2021004", "赵磊",   "男", "软件2101"), ("2021005", "孙丽",  "女", "软件2101"),
    ("2021006", "周涛",   "男", "软件2101"), ("2021007", "吴静",  "女", "软件2101"),
    ("2021008", "郑阳",   "男", "软件2101"), ("2021009", "冯雪",  "女", "软件2101"),
    ("2021010", "许晨",   "男", "软件2101"), ("2021011", "何丹",  "女", "软件2101"),
    ("2021012", "张军",   "男", "软件2102"), ("2021013", "王梅",  "女", "软件2102"),
    ("2021014", "李鹏",   "男", "软件2102"), ("2021015", "张丽",  "女", "软件2102"),
    ("2021016", "刘洋",   "男", "软件2102"), ("2021017", "杨帆",  "男", "软件2102"),
    ("2021018", "黄婷",   "女", "软件2102"), ("2021019", "徐杰",  "男", "软件2102"),
    ("2021020", "朱琳",   "女", "软件2102"),
    ("2021021", "胡俊",   "男", "软件2103"), ("2021022", "高婷",  "女", "软件2103"),
    ("2021023", "林峰",   "男", "软件2103"), ("2021024", "罗娜",  "女", "软件2103"),
    ("2021025", "宋波",   "男", "软件2103"), ("2021026", "谢颖",  "女", "软件2103"),
    ("2021027", "唐浩",   "男", "软件2103"), ("2021028", "韩雪",  "女", "软件2103"),
    ("2021029", "曹阳",   "男", "软件2103"), ("2031030", "袁琴",  "女", "软件2103"),
    ("2021031", "邓超",   "男", "软件2104"), ("2021032", "许薇",  "女", "软件2104"),
    ("2021033", "傅强",   "男", "软件2104"), ("2021034", "沈燕",  "女", "软件2104"),
    ("2021035", "曾涛",   "男", "软件2104"), ("2021036", "彭静",  "女", "软件2104"),
    ("2021037", "吕明",   "男", "软件2104"), ("2021038", "苏芳",  "女", "软件2104"),
    ("2021039", "卢伟",   "男", "软件2104"), ("2021040", "蒋敏",  "女", "软件2104"),
]
for no, name, gender, cls in new_students:
    cur.execute(
        "INSERT IGNORE INTO student (student_no, name, gender, class_id, phone, enrollment_date) "
        "VALUES (%s, %s, %s, %s, '', '2021-09-01')",
        (no, name, gender, class_ids[cls]))
print(f"OK  学生新增 {len(new_students)} 条 (目标 40 人)")

# ---------- 6. 选课分配: 每名学生选 2 门课, 分布错开 ----------
cur.execute("SELECT id FROM student ORDER BY id")
student_ids = [r[0] for r in cur.fetchall()]
cur.execute("SELECT id FROM course ORDER BY id")
course_ids = [r[0] for r in cur.fetchall()]
n_c = len(course_ids)
added = 0
for idx, sid in enumerate(student_ids):
    for c in ((idx) % n_c, (idx + 1) % n_c):  # 两门课
        cur.execute(
            "INSERT IGNORE INTO student_course (student_id, course_id, select_date) "
            "VALUES (%s, %s, '2026-09-05')", (sid, course_ids[c]))
        added += cur.rowcount
print(f"OK  选课新增 {added} 条")

# ---------- 7. 兜底校准 enrolled_count ----------
cur.execute(
    "UPDATE course c SET enrolled_count = "
    "(SELECT COUNT(*) FROM student_course sc WHERE sc.course_id = c.id)")
print("OK  enrolled_count 已校准")

# ---------- 验证 ----------
cur.execute("SELECT COUNT(*) FROM student");  print(f"\n学生总数: {cur.fetchone()[0]}")
cur.execute("SELECT COUNT(*) FROM class");    print(f"班级总数: {cur.fetchone()[0]}")
cur.execute("SELECT COUNT(*) FROM course");   print(f"课程总数: {cur.fetchone()[0]}")
cur.execute("SELECT class_name, (SELECT COUNT(*) FROM student s WHERE s.class_id=c.id) "
            "AS cnt FROM class c ORDER BY c.id")
for name, cnt in cur.fetchall():
    print(f"  {name}: {cnt} 人")
cur.execute("SELECT course_no, course_name, enrolled_count FROM course ORDER BY id")
print("课程选课人数:")
for no, name, cnt in cur.fetchall():
    print(f"  {no} {name}: {cnt} 人")

cur.close(); conn.close()
print("\n数据扩充完成")
