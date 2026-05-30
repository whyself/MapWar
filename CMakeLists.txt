cmake_minimum_required(VERSION 3.21)

project(MapWar VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Quick Qml Test)

qt_add_executable(MapWar
    src/main.cpp
)

qt_add_qml_module(MapWar
    URI MapWar
    VERSION 1.0
    QML_FILES
        src/view/Main.qml
)

target_link_libraries(MapWar
    PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::Qml
)

enable_testing()

qt_add_executable(MapWarTests
    MANUAL_FINALIZATION
    tests/model/tst_gameworld.cpp
)
set_target_properties(MapWarTests PROPERTIES WIN32_EXECUTABLE FALSE)
qt_finalize_target(MapWarTests)

target_link_libraries(MapWarTests
    PRIVATE
        Qt6::Core
        Qt6::Test
)

add_test(NAME MapWarTests COMMAND MapWarTests)
