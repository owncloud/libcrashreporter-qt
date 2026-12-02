find_package(Qt${QT_VERSION_MAJOR} COMPONENTS Test REQUIRED)

add_executable(tst_handler tst_handler.cpp)
target_link_libraries(tst_handler PRIVATE CrashReporterQt::Handler Qt::Test)
add_test(NAME tst_handler COMMAND tst_handler)
