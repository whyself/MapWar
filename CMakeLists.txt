cmake_minimum_required(VERSION 3.21)

project(MapWar VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Quick Qml Test)

set(MAPWAR_MODEL_SOURCES
    src/model/CombatSystem.cpp
    src/model/EnemyAiSystem.cpp
    src/model/GameWorld.cpp
    src/model/TileMap.cpp
    src/model/Unit.cpp
)

set(MAPWAR_CONTROLLER_SOURCES
    src/controller/GameController.cpp
)

qt_add_executable(MapWar
    src/main.cpp
    ${MAPWAR_MODEL_SOURCES}
    ${MAPWAR_CONTROLLER_SOURCES}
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

target_include_directories(MapWar PRIVATE src)

enable_testing()

qt_add_executable(MapWarTests
    MANUAL_FINALIZATION
    tests/model/tst_gameworld.cpp
    ${MAPWAR_MODEL_SOURCES}
    ${MAPWAR_CONTROLLER_SOURCES}
)
set_target_properties(MapWarTests PROPERTIES WIN32_EXECUTABLE FALSE)
qt_finalize_target(MapWarTests)

target_link_libraries(MapWarTests
    PRIVATE
        Qt6::Core
        Qt6::Test
)

target_include_directories(MapWarTests PRIVATE src)

add_test(NAME MapWarTests COMMAND MapWarTests)

if(WIN32)
    get_target_property(QT_CORE_LOCATION Qt6::Core IMPORTED_LOCATION)
    if(NOT QT_CORE_LOCATION)
        get_target_property(QT_CORE_LOCATION Qt6::Core IMPORTED_LOCATION_RELEASE)
    endif()
    if(NOT QT_CORE_LOCATION)
        get_target_property(QT_CORE_LOCATION Qt6::Core IMPORTED_LOCATION_DEBUG)
    endif()
    get_filename_component(QT_BIN_DIR "${QT_CORE_LOCATION}" DIRECTORY)
    set_tests_properties(MapWarTests PROPERTIES
        ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${QT_BIN_DIR}"
    )
endif()
