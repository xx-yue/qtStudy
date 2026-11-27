# -*- coding: utf-8 -*-
"""成绩记录补齐:
   - 检查/创建 trg_sc_insert 合并触发器 (人数维护 + 自动生成期末成绩记录)
   - 存量补齐: 所有缺"期末"成绩记录的选课行, 插入 score_value=NULL 的记录
   幂等可重复执行。"""
import pymysql

conn = pymysql.connect(
    host="127.0.0.1", port=3306, user="root", password="o88o88",
    charset="utf8mb4", autocommit=True, database="sms_db",
)
cur = conn.cursor()


def trigger_exists(name):
    cur.execute(
        "SELECT COUNT(*) FROM information_schema.TRIGGERS "
        "WHERE TRIGGER_SCHEMA=DATABASE() AND TRIGGER_NAME=%s", (name,))
    return cur.fetchone()[0] > 0


# ---------- 1. 确保合并触发器存在 (人数维护 + 自动成绩记录) ----------
if not trigger_exists("trg_sc_insert"):
    cur.execute(
        "CREATE TRIGGER trg_sc_insert AFTER INSERT ON student_course "
        "FOR EACH ROW BEGIN "
        "UPDATE course SET enrolled_count = enrolled_count + 1 WHERE id = NEW.course_id; "
        "INSERT IGNORE INTO score (student_id, course_id, exam_type, score_value) "
        "VALUES (NEW.student_id, NEW.course_id, '期末', NULL); "
        "END")
    print("OK  触发器 trg_sc_insert 已创建 (人数+自动成绩记录)")
else:
    print("SKIP 触发器 trg_sc_insert 已存在")

# ---------- 2. 存量补齐 ----------
# 每条选课记录必须有"期末"成绩行 (期中/补考仍按需添加)
cur.execute(
    "INSERT IGNORE INTO score (student_id, course_id, exam_type, score_value) "
    "SELECT sc.student_id, sc.course_id, '期末', NULL "
    "FROM student_course sc "
    "LEFT JOIN score s ON s.student_id = sc.student_id "
    "                  AND s.course_id = sc.course_id "
    "                  AND s.exam_type = '期末' "
    "WHERE s.id IS NULL")
print(f"OK  补齐期末成绩记录 {cur.rowcount} 条")

# ---------- 验证 ----------
cur.execute("SELECT COUNT(*) FROM student_course")
enroll = cur.fetchone()[0]
cur.execute("SELECT COUNT(*) FROM score WHERE exam_type='期末'")
final = cur.fetchone()[0]
cur.execute("SELECT COUNT(*) FROM score WHERE exam_type='期末' AND score_value IS NULL")
pending = cur.fetchone()[0]
cur.execute("SELECT COUNT(*) FROM score WHERE score_value IS NOT NULL")
recorded = cur.fetchone()[0]
print(f"\n选课总数: {enroll}")
print(f"期末成绩记录: {final}  (未录入 {pending} 条 / 已录入 {recorded} 条)")
print("结论:", "每条选课都有成绩记录 ✓" if final == enroll else "仍有缺失 ✗")
cur.close(); conn.close()
