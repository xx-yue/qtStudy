cmake_minimum_required(VERSION 3.16)

project(stude VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

qt_standard_project_setup()

# ---- 源码按分层组织: core / models / services / ui ----
qt_add_executable(appstude
    src/main.cpp
    src/core/DatabaseManager.cpp
    src/services/UserService.cpp
    src/services/StudentService.cpp
    src/services/ScoreService.cpp
    src/services/TeacherService.cpp
    src/services/CourseService.cpp
    src/services/EnrollmentService.cpp
    src/services/UserManageService.cpp
    src/ui/login/LoginDialog.cpp
    src/ui/main/MainWindow.cpp
    src/ui/student/StudentDialog.cpp
    src/ui/student/StudentManagementWidget.cpp
    src/ui/score/ScoreEditDialog.cpp
    src/ui/score/ScoreManagementWidget.cpp
    src/ui/teacher/TeacherDialog.cpp
    src/ui/teacher/TeacherManagementWidget.cpp
    src/ui/teacher/MyCoursesWidget.cpp
    src/ui/teacher/CourseDetailDialog.cpp
    src/ui/course/CourseDialog.cpp
    src/ui/course/CourseManagementWidget.cpp
    src/ui/enroll/EnrollmentDialog.cpp
    src/ui/enroll/EnrollmentManagementWidget.cpp
    src/ui/enroll/MyEnrollmentsWidget.cpp
    src/ui/enroll/CourseGrabWidget.cpp
    src/ui/user/UserDialog.cpp
    src/ui/user/UserManagementWidget.cpp
    src/ui/common/PaginationBar.cpp
)

target_include_directories(appstude PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(appstude PRIVATE
    Qt6::Widgets
    Qt6::Sql
)

set_target_properties(appstude PROPERTIES
    WIN32_EXECUTABLE TRUE
)

install(TARGETS appstude
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
