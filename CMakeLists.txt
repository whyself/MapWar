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
set_source_files_properties(src/view/BattleArt.js PROPERTIES
    QT_RESOURCE_ALIAS BattleArt.js
)
set_source_files_properties(src/view/components/HudPanel.qml PROPERTIES
    QT_RESOURCE_ALIAS components/HudPanel.qml
)
set_source_files_properties(src/view/components/CyberPanel.qml PROPERTIES
    QT_RESOURCE_ALIAS components/CyberPanel.qml
)
set_source_files_properties(src/view/components/CyberProgressBar.qml PROPERTIES
    QT_RESOURCE_ALIAS components/CyberProgressBar.qml
)
set_source_files_properties(src/view/components/TopRunStatus.qml PROPERTIES
    QT_RESOURCE_ALIAS components/TopRunStatus.qml
)
set_source_files_properties(src/view/components/CombatCorePanel.qml PROPERTIES
    QT_RESOURCE_ALIAS components/CombatCorePanel.qml
)
set_source_files_properties(src/view/components/SkillModuleRow.qml PROPERTIES
    QT_RESOURCE_ALIAS components/SkillModuleRow.qml
)
set_source_files_properties(src/view/components/CombatModulesPanel.qml PROPERTIES
    QT_RESOURCE_ALIAS components/CombatModulesPanel.qml
)
set_source_files_properties(src/view/components/TalentNode.qml PROPERTIES
    QT_RESOURCE_ALIAS components/TalentNode.qml
)
set_source_files_properties(src/view/components/TalentMatrix.qml PROPERTIES
    QT_RESOURCE_ALIAS components/TalentMatrix.qml
)
set_source_files_properties(src/view/components/SkillCardOverlay.qml PROPERTIES
    QT_RESOURCE_ALIAS components/SkillCardOverlay.qml
)
set_source_files_properties(src/view/components/IceSkillCard.qml PROPERTIES
    QT_RESOURCE_ALIAS components/IceSkillCard.qml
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
set_source_files_properties(src/view/components/FrostMenuButton.qml PROPERTIES
    QT_RESOURCE_ALIAS components/FrostMenuButton.qml
)
set_source_files_properties(src/view/components/FrostGroupBox.qml PROPERTIES
    QT_RESOURCE_ALIAS components/FrostGroupBox.qml
)
set_source_files_properties(src/view/components/FrostSlider.qml PROPERTIES
    QT_RESOURCE_ALIAS components/FrostSlider.qml
)
set_source_files_properties(src/view/components/MetalText.qml PROPERTIES
    QT_RESOURCE_ALIAS components/MetalText.qml
)
set_source_files_properties(src/view/assets/characters/hero-idle-4dir-v2.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/hero-idle-4dir-v2.png
)
set_source_files_properties(src/view/assets/characters/hero-move-4dir-v2.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/hero-move-4dir-v2.png
)
set_source_files_properties(src/view/assets/characters/hero-attack-4dir-v3.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/hero-attack-4dir-v3.png
)
set_source_files_properties(src/view/assets/characters/hero-dash-4dir-v4.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/hero-dash-4dir-v4.png
)
set_source_files_properties(src/view/assets/effects/flash-bomb-object-strip-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/effects/flash-bomb-object-strip-v1.png
)
set_source_files_properties(src/view/assets/effects/boss-entry-strip-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/effects/boss-entry-strip-v1.png
)
set_source_files_properties(src/view/assets/effects/stone-break-strip-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/effects/stone-break-strip-v1.png
)
set_source_files_properties(src/view/assets/effects/stone-break-boulder-strip-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/effects/stone-break-boulder-strip-v1.png
)
set_source_files_properties(src/view/assets/characters/slime-enemy-move-strip-v2.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-enemy-move-strip-v2.png
)
set_source_files_properties(src/view/assets/characters/slime-enemy-attack-strip-v2.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-enemy-attack-strip-v2.png
)
set_source_files_properties(src/view/assets/characters/slime-enemy-move-down-strip-v3.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-enemy-move-down-strip-v3.png
)
set_source_files_properties(src/view/assets/characters/slime-enemy-move-up-strip-v3.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-enemy-move-up-strip-v3.png
)
set_source_files_properties(src/view/assets/characters/slime-enemy-attack-down-strip-v3.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-enemy-attack-down-strip-v3.png
)
set_source_files_properties(src/view/assets/characters/slime-enemy-attack-up-strip-v3.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-enemy-attack-up-strip-v3.png
)
set_source_files_properties(src/view/assets/characters/slime-enemy-move-strip-v2-poison-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-enemy-move-strip-v2-poison-v1.png
)
set_source_files_properties(src/view/assets/characters/slime-enemy-move-down-strip-v3-poison-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-enemy-move-down-strip-v3-poison-v1.png
)
set_source_files_properties(src/view/assets/characters/slime-enemy-move-up-strip-v3-poison-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-enemy-move-up-strip-v3-poison-v1.png
)
set_source_files_properties(src/view/assets/characters/slime-enemy-attack-strip-v2-poison-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-enemy-attack-strip-v2-poison-v1.png
)
set_source_files_properties(src/view/assets/characters/slime-enemy-attack-down-strip-v3-poison-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-enemy-attack-down-strip-v3-poison-v1.png
)
set_source_files_properties(src/view/assets/characters/slime-enemy-attack-up-strip-v3-poison-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-enemy-attack-up-strip-v3-poison-v1.png
)
set_source_files_properties(src/view/assets/characters/slime-enemy-death-strip-v3.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-enemy-death-strip-v3.png
)
set_source_files_properties(src/view/assets/characters/slime-enemy-death-back-strip-v4.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-enemy-death-back-strip-v4.png
)
set_source_files_properties(src/view/assets/characters/slime-reanimated-move-4dir-v3.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-reanimated-move-4dir-v3.png
)
set_source_files_properties(src/view/assets/characters/slime-reanimated-attack-4dir-v4.png PROPERTIES
    QT_RESOURCE_ALIAS assets/characters/slime-reanimated-attack-4dir-v4.png
)
set_source_files_properties(src/view/assets/menu/start-menu-poster-ice-sea-soda-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/menu/start-menu-poster-ice-sea-soda-v1.png
)
set_source_files_properties(src/view/assets/menu/menu-title-metallic-silver-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/menu/menu-title-metallic-silver-v1.png
)
set_source_files_properties(src/view/assets/menu/labels/menu-label-start-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/menu/labels/menu-label-start-v1.png
)
set_source_files_properties(src/view/assets/menu/labels/menu-label-difficulty-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/menu/labels/menu-label-difficulty-v1.png
)
set_source_files_properties(src/view/assets/menu/labels/menu-label-media-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/menu/labels/menu-label-media-v1.png
)
set_source_files_properties(src/view/assets/menu/labels/menu-label-records-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/menu/labels/menu-label-records-v1.png
)
set_source_files_properties(src/view/assets/menu/labels/menu-label-exit-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/menu/labels/menu-label-exit-v1.png
)
set_source_files_properties(src/view/assets/menu/labels/menu-label-back-v1.png PROPERTIES
    QT_RESOURCE_ALIAS assets/menu/labels/menu-label-back-v1.png
)
set_source_files_properties(src/view/assets/fonts/NotoSansSC-VF.ttf PROPERTIES
    QT_RESOURCE_ALIAS assets/fonts/NotoSansSC-VF.ttf
)
set_source_files_properties(src/view/assets/map/terrain-ai-grass-v2.png PROPERTIES
    QT_RESOURCE_ALIAS assets/map/terrain-ai-grass-v2.png
)
set_source_files_properties(src/view/assets/map/obstacle-ai-split-rock-v2.png PROPERTIES
    QT_RESOURCE_ALIAS assets/map/obstacle-ai-split-rock-v2.png
)
set_source_files_properties(src/view/assets/map/obstacle-ai-boulder-cluster-v2.png PROPERTIES
    QT_RESOURCE_ALIAS assets/map/obstacle-ai-boulder-cluster-v2.png
)

qt_add_qml_module(MapWar
    URI MapWar
    VERSION 1.0
    QML_FILES
        src/view/Main.qml
        src/view/GameScene.qml
        src/view/BattleArt.js
        src/view/components/HudPanel.qml
        src/view/components/CyberPanel.qml
        src/view/components/CyberProgressBar.qml
        src/view/components/TopRunStatus.qml
        src/view/components/CombatCorePanel.qml
        src/view/components/SkillModuleRow.qml
        src/view/components/CombatModulesPanel.qml
        src/view/components/TalentNode.qml
        src/view/components/TalentMatrix.qml
        src/view/components/SkillCardOverlay.qml
        src/view/components/IceSkillCard.qml
        src/view/components/BossHealthBar.qml
        src/view/components/PauseOverlay.qml
        src/view/components/GameOverOverlay.qml
        src/view/components/StartMenu.qml
        src/view/components/VictoryOverlay.qml
        src/view/components/FrostMenuButton.qml
        src/view/components/FrostGroupBox.qml
        src/view/components/FrostSlider.qml
        src/view/components/MetalText.qml
    RESOURCES
        src/view/assets/characters/hero-idle-4dir-v2.png
        src/view/assets/characters/hero-move-4dir-v2.png
        src/view/assets/characters/hero-attack-4dir-v3.png
        src/view/assets/characters/hero-dash-4dir-v4.png
        src/view/assets/effects/flash-bomb-object-strip-v1.png
        src/view/assets/effects/boss-entry-strip-v1.png
        src/view/assets/effects/stone-break-strip-v1.png
        src/view/assets/effects/stone-break-boulder-strip-v1.png
        src/view/assets/characters/slime-enemy-move-strip-v2.png
        src/view/assets/characters/slime-enemy-attack-strip-v2.png
        src/view/assets/characters/slime-enemy-move-down-strip-v3.png
        src/view/assets/characters/slime-enemy-move-up-strip-v3.png
        src/view/assets/characters/slime-enemy-attack-down-strip-v3.png
        src/view/assets/characters/slime-enemy-attack-up-strip-v3.png
        src/view/assets/characters/slime-enemy-move-strip-v2-poison-v1.png
        src/view/assets/characters/slime-enemy-move-down-strip-v3-poison-v1.png
        src/view/assets/characters/slime-enemy-move-up-strip-v3-poison-v1.png
        src/view/assets/characters/slime-enemy-attack-strip-v2-poison-v1.png
        src/view/assets/characters/slime-enemy-attack-down-strip-v3-poison-v1.png
        src/view/assets/characters/slime-enemy-attack-up-strip-v3-poison-v1.png
        src/view/assets/characters/slime-enemy-death-strip-v3.png
        src/view/assets/characters/slime-enemy-death-back-strip-v4.png
        src/view/assets/characters/slime-reanimated-move-4dir-v3.png
        src/view/assets/characters/slime-reanimated-attack-4dir-v4.png
        src/view/assets/menu/start-menu-poster-ice-sea-soda-v1.png
        src/view/assets/menu/menu-title-metallic-silver-v1.png
        src/view/assets/menu/labels/menu-label-start-v1.png
        src/view/assets/menu/labels/menu-label-difficulty-v1.png
        src/view/assets/menu/labels/menu-label-media-v1.png
        src/view/assets/menu/labels/menu-label-records-v1.png
        src/view/assets/menu/labels/menu-label-exit-v1.png
        src/view/assets/menu/labels/menu-label-back-v1.png
        src/view/assets/fonts/NotoSansSC-VF.ttf
        src/view/assets/map/terrain-ai-grass-v2.png
        src/view/assets/map/obstacle-ai-split-rock-v2.png
        src/view/assets/map/obstacle-ai-boulder-cluster-v2.png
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
