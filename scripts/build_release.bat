@echo off
REM ============================================================
REM  Build Release + Assemble Package (one-click script)
REM  Edit the 4 path variables below to match your machine,
REM  then run in cmd:  scripts\build_release.bat
REM  NOTE: keep this file ASCII-only (no Chinese) to avoid
REM        codepage issues in cmd.exe.
REM ============================================================

REM ---- Qt 6 (MinGW 64-bit) install dir ----
set QT_DIR=D:\app2\qt6\6.12.1\mingw_64
REM ---- Qt Tools dir (contains CMake_64 and Ninja) ----
set QT_TOOLS=D:\app2\qt6\Tools
REM ---- MySQL bin dir (provides mysqldump for database dump) ----
set MYSQL_BIN=D:\app2\phpstudy_pro\Extensions\MySQL8.0.12\bin
REM ---- Source of libmysql.dll (must match your MySQL client) ----
set LIBMYSQL_SRC=D:\app2\Anaconda\Library\bin\libmysql.dll
REM ---- MySQL login for live dump (step 5) ----
set DB_USER=root
set DB_PASS=o88o88

set CMAKE=%QT_TOOLS%\CMake_64\bin\cmake.exe
set NINJA=%QT_TOOLS%\Ninja\ninja.exe
set BUILD_DIR=%CD%\build\release
set PKG_DIR=%CD%\release_package

echo [1/5] Configure Release build ...
"%CMAKE%" -S . -B "%BUILD_DIR%" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="%QT_DIR%" -DCMAKE_MAKE_PROGRAM="%NINJA%"
if errorlevel 1 goto :fail

echo [2/5] Build ...
"%CMAKE%" --build "%BUILD_DIR%"
if errorlevel 1 goto :fail

echo [3/5] Assemble package ...
if exist "%PKG_DIR%" rmdir /s /q "%PKG_DIR%"
mkdir "%PKG_DIR%"
copy "%BUILD_DIR%\appstude.exe" "%PKG_DIR%\" >nul
pushd "%PKG_DIR%"
call "%QT_DIR%\bin\windeployqt.exe" --release appstude.exe
if errorlevel 1 goto :fail2
popd
copy "%LIBMYSQL_SRC%" "%PKG_DIR%\libmysql.dll" >nul

echo [4/5] Copy database dump and config template ...
copy "sql\dump.sql" "%PKG_DIR%\dump.sql" >nul
copy "deploy\config.template.ini" "%PKG_DIR%\config.ini" >nul
copy "deploy\deploy_notes.txt" "%PKG_DIR%\deploy_notes.txt" >nul

echo [5/5] Dump live database ...
if exist "%MYSQL_BIN%\mysqldump.exe" (
    "%MYSQL_BIN%\mysqldump.exe" -u %DB_USER% -p%DB_PASS% --databases sms_db --default-character-set=utf8mb4 --add-drop-database --triggers > "%PKG_DIR%\dump.sql" 2>nul
    echo     dump.sql updated from live database.
) else (
    echo     mysqldump.exe not found, skip live dump (use sql\dump.sql in repo).
)

echo.
echo ============================================================
echo  DONE. Package directory: %PKG_DIR%
echo  Next steps on target machine: see deploy_notes.txt
echo ============================================================
goto :eof

:fail2
popd
:fail
echo.
echo BUILD FAILED - check error messages above.
exit /b 1
