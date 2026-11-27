# -*- coding: utf-8 -*-
"""补充 score 表未录入的成绩 (仅填充 score_value IS NULL 的行, 不覆盖已有分数)
   分布: 正态(均值78, 标准差10), 限定 40~98, 保留 1 位小数; 考试日期按课程分配
   固定随机种子, 结果可复现。幂等: 已录入的行不会被改动。"""
import random

import pymysql

random.seed(42)
conn = pymysql.connect(
    host="127.0.0.1", port=3306, user="root", password="o88o88",
    charset="utf8mb4", autocommit=True, database="sms_db",
)
cur = conn.cursor()

# 各课程期末考试日期
cur.execute("SELECT id, course_no FROM course ORDER BY id")
course_ids = cur.fetchall()
exam_dates = {
    cid: f"2027-01-{10 + i}" for i, (cid, _) in enumerate(course_ids)
}

# 取出所有未录入的成绩行
cur.execute(
    "SELECT id FROM score WHERE score_value IS NULL ORDER BY id")
pending_ids = [r[0] for r in cur.fetchall()]
print(f"待录入成绩: {len(pending_ids)} 条")

filled = 0
for sid in pending_ids:
    # 正态分布 + 截断到 40~98
    v = random.gauss(78, 10)
    v = max(40.0, min(98.0, v))
    v = round(v, 1)
    cur.execute(
        "UPDATE score SET score_value = %s, exam_date = %s "
        "WHERE id = %s AND score_value IS NULL",   # 幂等保护
        (v, exam_dates.get(sid, "2027-01-10"), sid))
    filled += cur.rowcount
print(f"OK  已填充 {filled} 条")

# ---------- 统计验证 ----------
cur.execute("SELECT COUNT(*) FROM score WHERE score_value IS NULL")
print("剩余待录入:", cur.fetchone()[0])
cur.execute(
    "SELECT COUNT(*), ROUND(AVG(score_value),1), MIN(score_value), MAX(score_value), "
    "       SUM(score_value < 60), SUM(score_value >= 90) "
    "FROM score WHERE score_value IS NOT NULL")
total, avg, lo, hi, fail, excellent = cur.fetchone()
print(f"已录入: {total} 条  平均分 {avg}  最低 {lo}  最高 {hi}")
print(f"不及格(<60): {fail} 条   优秀(>=90): {excellent} 条")
cur.execute("""SELECT c.course_no, c.course_name, COUNT(*), ROUND(AVG(s.score_value),1)
               FROM score s JOIN course c ON c.id = s.course_id
               WHERE s.score_value IS NOT NULL GROUP BY c.id ORDER BY c.course_no""")
print("各课程平均分:")
for no, name, cnt, avg_c in cur.fetchall():
    print(f"  {no} {name}: {cnt} 人, 平均 {avg_c}")
cur.close(); conn.close()
print("\n成绩补充完成")
