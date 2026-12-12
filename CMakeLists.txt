cmake_minimum_required(VERSION 3.21)

project(MapWar VERSION 3.0 LANGUAGES CXX)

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
    src/model/world/Draft.cpp
    src/model/world/Night.cpp
)

set(MAPWAR_CONTROLLER_SOURCES
    src/controller/GameController.cpp
    src/controller/SnapshotMapper.cpp
)

if(MSVC)
    add_compile_options(/utf-8)
    # With a UTF-8 console and a GBK system locale CMake can misdecode
    # /showIncludes. Verify the prefix before trusting incremental builds.
    if(CMAKE_GENERATOR MATCHES "Ninja")
        file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/include_probe.cpp" "#include <stddef.h>\n")
        execute_process(COMMAND "${CMAKE_CXX_COMPILER}" /nologo /Zs /showIncludes
            "${CMAKE_CURRENT_BINARY_DIR}/include_probe.cpp"
            OUTPUT_VARIABLE include_output ERROR_VARIABLE include_errors ENCODING UTF-8)
        if("${include_output}${include_errors}" MATCHES "注意: 包含文件:  ")
            set(CMAKE_CL_SHOWINCLUDES_PREFIX "注意: 包含文件:  ")
        endif()
    endif()
endif()

add_library(MapWarCore STATIC ${MAPWAR_MODEL_SOURCES} ${MAPWAR_CONTROLLER_SOURCES})
target_include_directories(MapWarCore PUBLIC src)
target_link_libraries(MapWarCore PUBLIC Qt6::Core)

add_library(MapWarPresentation STATIC src/audio/Audio.cpp src/view/BattleField.cpp src/view/Actors.cpp)
target_link_libraries(MapWarPresentation PUBLIC MapWarCore Qt6::Quick Qt6::Qml)
if(WIN32)
    target_link_libraries(MapWarPresentation PRIVATE winmm)
endif()

function(add_game_ui target)
    target_link_libraries(${target} PRIVATE MapWarPresentation)
    qt_add_resources(${target} "eclipse" PREFIX "/MapWar" BASE src/view FILES
        src/view/Main.qml
        src/view/eclipse/Menu.qml
        src/view/eclipse/Action.qml
        src/view/eclipse/Hud.qml
        src/view/eclipse/Sigil.qml
        src/view/eclipse/Cards.qml
        src/view/eclipse/Interlude.qml
        src/view/assets/eclipse/relics.png
        src/view/assets/eclipse/title.png
        src/view/assets/eclipse/moon.png
        src/view/assets/eclipse/sigils.png
        src/view/assets/eclipse/court.png
    )
endfunction()
add_library(RiftCore STATIC src/rift/Run.cpp src/rift/Combat.cpp src/rift/Enemies.cpp)
target_include_directories(RiftCore PUBLIC src)
add_library(RiftScene STATIC src/rift/Arena.cpp src/rift/Paint.cpp)
target_link_libraries(RiftScene PUBLIC RiftCore MapWarPresentation)
function(add_rift_ui target)
    target_link_libraries(${target} PRIVATE RiftScene)
    qt_add_resources(${target} "rift" PREFIX "/MapWar" BASE src/view FILES
        src/view/rift/Main.qml src/view/rift/Menu.qml src/view/rift/Choices.qml src/view/rift/Hud.qml
        src/view/eclipse/Action.qml src/view/eclipse/Sigil.qml
        src/view/assets/eclipse/title.png src/view/assets/eclipse/moon.png src/view/assets/eclipse/rift.png
        src/view/assets/eclipse/sigils.png src/view/assets/eclipse/relics.png src/view/assets/eclipse/paths.png
    )
endfunction()
qt_add_executable(MapWar WIN32 src/rift/main.cpp)
add_rift_ui(MapWar)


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
    )
    set_target_properties(${target} PROPERTIES WIN32_EXECUTABLE FALSE)
    target_link_libraries(${target} PRIVATE MapWarCore Qt6::Test)
    qt_finalize_target(${target})
    add_test(NAME ${target} COMMAND ${target} -o -,txt)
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
add_mapwar_test(MapWarControllerTests tests/controller/tst_gamecontroller.cpp)

add_mapwar_test(MapWarViewTests tests/view/tst_view.cpp)
add_game_ui(MapWarViewTests)
set_tests_properties(MapWarViewTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QT_QUICK_CONTROLS_STYLE=Basic")
if(WIN32)
    set_property(TEST MapWarViewTests APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=$ENV{WINDIR}/Fonts")
endif()
add_mapwar_test(MapWarRunTests tests/model/tst_run.cpp)
option(MAPWAR_BUILD_PREVIEW "Build the optional offscreen capture tool" OFF)
if(MAPWAR_BUILD_PREVIEW)
    qt_add_executable(MapWarPreview tools/rift_capture.cpp)
    add_rift_ui(MapWarPreview)
    add_executable(RiftBenchmark tests/rift/bench.cpp)
    target_link_libraries(RiftBenchmark PRIVATE RiftCore)
    target_link_libraries(MapWarPreview PRIVATE Qt6::Test)
endif()
add_mapwar_test(MapWarNightTests tests/model/tst_night.cpp)
add_mapwar_test(RiftTests tests/rift/tst_rift.cpp)
target_link_libraries(RiftTests PRIVATE RiftCore)
add_mapwar_test(RiftWindowTests tests/rift/tst_window.cpp)
add_rift_ui(RiftWindowTests)
set_tests_properties(RiftWindowTests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")
if(WIN32)
    set_property(TEST RiftWindowTests APPEND PROPERTY ENVIRONMENT "QT_QPA_FONTDIR=$ENV{WINDIR}/Fonts")
endif()
