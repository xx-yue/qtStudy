# -*- coding: utf-8 -*-
"""数据扩充 V2:
   - 修正学号笔误 2031030 -> 2021030
   - 补全所有学生电话 (2021级=139, 2022级=137, 2023级=138 开头 + 0000 + 学号后四位)
   - 新增班级 软件2201 / 软件2301, 各 10 名学生 (学号 2022001~ / 2023001~)
   - 新增课程 C005 Java程序设计(22级), C006 数据结构(23级), 并完成选课关联
   幂等可重复执行。"""
import pymysql

conn = pymysql.connect(
    host="127.0.0.1", port=3306, user="root", password="o88o88",
    charset="utf8mb4", autocommit=True, database="sms_db",
)
cur = conn.cursor()

# ---------- 0. 修正学号笔误 ----------
cur.execute("UPDATE student SET student_no='2021030' WHERE student_no='2031030'")
print(f"OK  学号修正 {cur.rowcount} 条")

# ---------- 1. 班级 +2 ----------
cur.execute(
    "INSERT IGNORE INTO class (class_name, grade, major) VALUES "
    "('软件2201', '2022级', '软件工程'), ('软件2301', '2023级', '软件工程')")
print(f"OK  班级新增 {cur.rowcount} 条")
cur.execute("SELECT id, class_name FROM class")
class_ids = {name: cid for cid, name in cur.fetchall()}

# ---------- 2. 新增 2022 / 2023 级学生 ----------
new_students = [  # (学号, 姓名, 性别, 班级, 入学日期)
    ("2022001", "马超", "男", "软件2201", "2022-09-01"), ("2022002", "郭鑫", "女", "软件2201", "2022-09-01"),
    ("2022003", "唐晨", "男", "软件2201", "2022-09-01"), ("2022004", "韩磊", "男", "软件2201", "2022-09-01"),
    ("2022005", "曹颖", "女", "软件2201", "2022-09-01"), ("2022006", "严浩", "男", "软件2201", "2022-09-01"),
    ("2022007", "华倩", "女", "软件2201", "2022-09-01"), ("2022008", "金鹏", "男", "软件2201", "2022-09-01"),
    ("2022009", "魏娜", "女", "软件2201", "2022-09-01"), ("2022010", "陶健", "男", "软件2201", "2022-09-01"),
    ("2023001", "梁雪", "女", "软件2301", "2023-09-01"), ("2023002", "宋洋", "男", "软件2301", "2023-09-01"),
    ("2023003", "潘婷", "女", "软件2301", "2023-09-01"), ("2023004", "杜鹏", "男", "软件2301", "2023-09-01"),
    ("2023005", "夏露", "女", "软件2301", "2023-09-01"), ("2023006", "章涵", "男", "软件2301", "2023-09-01"),
    ("2023007", "方圆", "女", "软件2301", "2023-09-01"), ("2023008", "崔健", "男", "软件2301", "2023-09-01"),
    ("2023009", "钟灵", "女", "软件2301", "2023-09-01"), ("2023010", "尹航", "男", "软件2301", "2023-09-01"),
]
for no, name, gender, cls, enroll in new_students:
    phone = "1370000" + no[-4:]
    cur.execute(
        "INSERT IGNORE INTO student (student_no, name, gender, class_id, phone, enrollment_date) "
        "VALUES (%s,%s,%s,%s,%s,%s)", (no, name, gender, class_ids[cls], phone, enroll))
print(f"OK  学生新增 {len(new_students)} 条")

# ---------- 3. 补全 2021 级学生的电话 ----------
cur.execute("SELECT student_no FROM student WHERE phone = '' OR phone IS NULL")
missing = [r[0] for r in cur.fetchall()]
for no in missing:
    cur.execute("UPDATE student SET phone=%s WHERE student_no=%s",
                ("1390000" + no[-4:], no))
print(f"OK  补全电话 {len(missing)} 条")

# ---------- 4. 课程 +2 ----------
cur.execute(
    "INSERT IGNORE INTO course (course_no, course_name, credit, hours, teacher_id, semester) VALUES "
    "('C005', 'Java程序设计', 4.0, 64, 1, '2026-2027-1'), "
    "('C006', '数据结构',     3.5, 56, 2, '2026-2027-1')")
print(f"OK  课程新增 {cur.rowcount} 条")

# ---------- 5. 选课关联: 22级->C005, 23级->C006 ----------
cur.execute("SELECT id FROM course WHERE course_no='C005'")
c005 = cur.fetchone()[0]
cur.execute("SELECT id FROM course WHERE course_no='C006'")
c006 = cur.fetchone()[0]
added = 0
for cno, cid in (("2022%", c005), ("2023%", c006)):
    cur.execute("SELECT id FROM student WHERE student_no LIKE %s", (cno,))
    for (sid,) in cur.fetchall():
        cur.execute("INSERT IGNORE INTO student_course (student_id, course_id, select_date) "
                    "VALUES (%s, %s, '2026-09-05')", (sid, cid))
        added += cur.rowcount
print(f"OK  选课新增 {added} 条")

# ---------- 验证 ----------
cur.execute("SELECT COUNT(*) FROM student");          print(f"\n学生总数: {cur.fetchone()[0]}")
cur.execute("SELECT LEFT(student_no,4) y, COUNT(*) FROM student GROUP BY y ORDER BY y")
for y, c in cur.fetchall(): print(f"  {y} 级: {c} 人")
cur.execute("SELECT course_no, course_name, enrolled_count FROM course ORDER BY id")
for no, name, cnt in cur.fetchall(): print(f"  {no} {name}: {cnt} 人")
cur.execute("SELECT COUNT(*) FROM student WHERE phone='' OR phone IS NULL")
print(f"缺电话学生: {cur.fetchone()[0]}")
cur.close(); conn.close()
print("\n数据扩充 V2 完成")
