cmake_minimum_required(VERSION 3.21)

project(MapWar VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Quick Qml Test)

set(MAPWAR_MODEL_SOURCES
    src/model/core/TileMap.cpp
    src/model/core/Unit.cpp
    src/model/combat/CombatSystem.cpp
    src/model/progression/SkillSystem.cpp
    src/model/ai/EnemyAiSystem.cpp
    src/model/ai/AllyAiSystem.cpp
    src/model/ai/BossSystem.cpp
    src/model/world/GameWorld.cpp
)

set(MAPWAR_CONTROLLER_SOURCES
    src/controller/GameController.cpp
    src/controller/SnapshotMapper.cpp
)

qt_add_executable(MapWar
    src/main.cpp
    ${MAPWAR_MODEL_SOURCES}
    ${MAPWAR_CONTROLLER_SOURCES}
)

set_source_files_properties(src/view/Main.qml PROPERTIES
    QT_RESOURCE_ALIAS Main.qml
)
set_source_files_properties(src/view/GameScene.qml PROPERTIES
    QT_RESOURCE_ALIAS GameScene.qml
)
set_source_files_properties(src/view/components/HudPanel.qml PROPERTIES
    QT_RESOURCE_ALIAS components/HudPanel.qml
)
set_source_files_properties(src/view/components/SkillCardOverlay.qml PROPERTIES
    QT_RESOURCE_ALIAS components/SkillCardOverlay.qml
)
set_source_files_properties(src/view/components/BossHealthBar.qml PROPERTIES
    QT_RESOURCE_ALIAS components/BossHealthBar.qml
)
set_source_files_properties(src/view/components/PauseOverlay.qml PROPERTIES
    QT_RESOURCE_ALIAS components/PauseOverlay.qml
)
set_source_files_properties(src/view/components/GameOverOverlay.qml PROPERTIES
    QT_RESOURCE_ALIAS components/GameOverOverlay.qml
)
set_source_files_properties(src/view/components/StartMenu.qml PROPERTIES
    QT_RESOURCE_ALIAS components/StartMenu.qml
)
set_source_files_properties(src/view/components/VictoryOverlay.qml PROPERTIES
    QT_RESOURCE_ALIAS components/VictoryOverlay.qml
)

qt_add_qml_module(MapWar
    URI MapWar
    VERSION 1.0
    QML_FILES
        src/view/Main.qml
        src/view/GameScene.qml
        src/view/components/HudPanel.qml
        src/view/components/SkillCardOverlay.qml
        src/view/components/BossHealthBar.qml
        src/view/components/PauseOverlay.qml
        src/view/components/GameOverOverlay.qml
        src/view/components/StartMenu.qml
        src/view/components/VictoryOverlay.qml
)

target_link_libraries(MapWar
    PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::Qml
)

target_include_directories(MapWar PRIVATE src)

enable_testing()

if(WIN32)
    get_target_property(QT_CORE_LOCATION Qt6::Core IMPORTED_LOCATION)
    if(NOT QT_CORE_LOCATION)
        get_target_property(QT_CORE_LOCATION Qt6::Core IMPORTED_LOCATION_RELEASE)
    endif()
    if(NOT QT_CORE_LOCATION)
        get_target_property(QT_CORE_LOCATION Qt6::Core IMPORTED_LOCATION_DEBUG)
    endif()
    get_filename_component(QT_BIN_DIR "${QT_CORE_LOCATION}" DIRECTORY)
endif()

function(add_mapwar_test target source)
    qt_add_executable(${target} MANUAL_FINALIZATION
        ${source}
        ${MAPWAR_MODEL_SOURCES}
        ${ARGN}
    )
    set_target_properties(${target} PROPERTIES WIN32_EXECUTABLE FALSE)
    target_link_libraries(${target} PRIVATE Qt6::Core Qt6::Test)
    target_include_directories(${target} PRIVATE src)
    qt_finalize_target(${target})
    add_test(NAME ${target} COMMAND ${target})
    if(WIN32)
        set_tests_properties(${target} PROPERTIES
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${QT_BIN_DIR}"
        )
    endif()
endfunction()

add_mapwar_test(MapWarWorldTests tests/model/tst_gameworld.cpp)
add_mapwar_test(MapWarProgressionTests tests/model/tst_progression.cpp)
add_mapwar_test(MapWarSkillTests tests/model/tst_skills.cpp)
add_mapwar_test(MapWarBossTests tests/model/tst_boss.cpp)
add_mapwar_test(MapWarControllerTests tests/controller/tst_gamecontroller.cpp
    ${MAPWAR_CONTROLLER_SOURCES})
