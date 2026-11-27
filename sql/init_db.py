# -*- coding: utf-8 -*-
"""在 127.0.0.1:3306 上执行 sms_db_schema.sql 初始化数据库"""
import pymysql

SQL_PATH = r"D:\app3\c++\stude\sql\sms_db_schema.sql"

with open(SQL_PATH, encoding="utf-8") as f:
    sql_text = f.read()

# 去掉注释行后按分号切分语句
statements = []
buf = []
for line in sql_text.splitlines():
    if line.strip().startswith("--"):
        continue
    buf.append(line)
for stmt in "\n".join(buf).split(";"):
    if stmt.strip():
        statements.append(stmt.strip())

conn = pymysql.connect(
    host="127.0.0.1", port=3306, user="root", password="o88o88",
    charset="utf8mb4", autocommit=True,
)
cur = conn.cursor()
try:
    for i, stmt in enumerate(statements, 1):
        head = stmt.splitlines()[0][:60]
        try:
            cur.execute(stmt)
            print(f"[{i:02d}] OK   {head}")
        except pymysql.err.MySQLError as e:
            # 重复插入种子数据时忽略
            if e.args[0] == 1062:
                print(f"[{i:02d}] SKIP {head} (重复数据)")
            else:
                raise
    # 验证
    cur.execute("USE sms_db")
    cur.execute("SHOW TABLES")
    tables = [r[0] for r in cur.fetchall()]
    print("\n建表结果:", tables)
    for t in tables:
        cur.execute(f"SELECT COUNT(*) FROM `{t}`")
        print(f"  {t}: {cur.fetchone()[0]} 条数据")
finally:
    cur.close()
    conn.close()
print("\n数据库初始化完成")
