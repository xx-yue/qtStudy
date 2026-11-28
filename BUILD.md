# 构建与打包指南

从源码构建「学生成绩管理系统」的完整流程。若只想直接使用，请到 Gitee 发行版下载打包好的 `release_package.zip`，按包内 `部署说明.txt` 操作即可。

## 一、环境要求

| 工具 | 版本/说明 |
|---|---|
| Qt | 6.12+（**MinGW 64 位** 套件，含 CMake、Ninja 工具） |
| MySQL | 8.0 或 5.7（服务器，本机或远程均可） |
| 编译器 | Qt 自带 MinGW（不要混用 MSVC 与 MinGW） |

**关键前提：QMYSQL 数据库驱动**。Qt 开源版不自带 MySQL 驱动，两种获取方式：

1. **直接复用本项目发布包里的**（推荐，需同版本 Qt MinGW）：
   从 Gitee 发行版下载 `release_package.zip`，把 `sqldrivers\qsqlmysql.dll` 复制到你的
   `Qt安装目录\6.x.x\mingw_64\plugins\sqldrivers\`，同时把包里的 `libmysql.dll`
   放到 PATH 可见的目录（或直接放进系统目录）。
2. 自行编译 Qt 的 qtbase mysql 插件（官方 wiki：`Qt SQL plugin / How to build the MySQL plugin`）。

## 二、一键构建打包（推荐）

```bat
git clone git@gitee.com:lookplanes/qt-student-management-system.git
cd qt-student-management-system
:: 先编辑 scripts\build_release.bat 顶部 4 个路径变量：
::   QT_DIR / QT_TOOLS / MYSQL_BIN / LIBMYSQL_SRC
scripts\build_release.bat
```

脚本自动完成：Release 配置编译 → 新建 `release_package\` → windeployqt 部署依赖 →
拷 MySQL 驱动底层 DLL → 拷 `dump.sql`/`config.ini`/`部署说明.txt` → （可选）从本机数据库重新导出 dump。

## 三、手动构建

```bat
:: 1. 配置（把三个路径换成你的实际安装位置）
D:\...\CMake_64\bin\cmake.exe -S . -B build\release -G Ninja ^
    -DCMAKE_BUILD_TYPE=Release ^
    -DCMAKE_PREFIX_PATH=D:\...\6.x.x\mingw_64 ^
    -DCMAKE_MAKE_PROGRAM=D:\...\Tools\Ninja\ninja.exe

:: 2. 编译
D:\...\CMake_64\bin\cmake.exe --build build\release
:: 产物: build\release\appstude.exe

:: 3. 部署依赖
cd release_package (先建目录并拷入 exe)
D:\...\6.x.x\mingw_64\bin\windeployqt.exe --release appstude.exe
:: 再补: sqldrivers\qsqlmysql.dll(若缺) + libmysql.dll
```

## 四、数据库初始化

**方式 A：导入完整备份（推荐，数据+账号一步到位）**

```bat
mysql -u root -p < dump.sql
```

`dump.sql` 含建库语句、7 张表数据、3 个触发器和全部登录账号。
（可用 `scripts\build_release.bat` 第 5 步从本机实时重新导出。）

**方式 B：从零初始化**（干净环境）

```
mysql -u root -p < sql/sms_db_schema.sql   建库+表+触发器+种子数据+自动生成账号
python sql/expand_data_v2.py               补充 2022/2023 级学生与新课程 (需 pymysql)
python sql/backfill_scores.py              校验成绩记录完整性
```

**方式 C：只做开发验证**（脚本与导入都跳过，直接跑 `sql/sms_db_schema.sql` 的种子数据即可登录）

## 五、运行前配置

复制 `deploy\config.template.ini` 为 exe 旁的 `config.ini`，修改：

```ini
[database]
host=127.0.0.1        # 数据库地址
port=3306
user=root             # 数据库账号
password=CHANGE_ME    # 数据库密码
database=sms_db
```

双击 `appstude.exe`，状态栏会显示实际连接信息。

默认账号：`admin/admin123`、`teacher/teacher123`、`T002/123456`、学生=学号/`123456`。

## 六、发布（维护者）

```bat
scripts\build_release.bat
:: 压缩发布包
tar -a -c -f student-management-release.zip release_package
```

然后到 Gitee 仓库页 →「发行版」→「新建发行版」→ 填版本号（如 `v1.0.0`）与说明 →
上传 `student-management-release.zip`（Gitee 单附件上限 100MB，本包压缩后远小于此）→ 发布。
源码用户即可在「发行版」页直接下载免构建版本。

## 七、目录结构

```
├── CMakeLists.txt            # 工程定义
├── src/                      # 源码 (core/models/services/ui 分层)
├── sql/                      # 建库脚本 + 数据脚本 + dump.sql
├── deploy/                   # config 模板 + 部署说明模板 (进 git)
├── scripts/build_release.bat # 一键构建打包脚本 (进 git)
├── build/                    # 构建产物 (gitignore)
└── release_package/          # 发布包产物 (gitignore, 走 Gitee 发行版)
```
