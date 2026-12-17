# ============================================================================
# NovaUIExamples.cmake — Standalone Demos & 10 Commercial Scenario Apps
# ============================================================================
if(NOT NOVAUI_BUILD_EXAMPLES)
    return()
endif()

add_executable(game_hud_io_demo examples/game_hud_io_demo/main.cpp)
target_link_libraries(game_hud_io_demo PRIVATE NovaUI::Core NovaUI::IO NovaUI::D3D12 NovaUI::Headless NovaUI::DevTools)
novaui_apply_warnings(game_hud_io_demo)

if(NOT (NOVAUI_BUILD_WIN32_D2D AND WIN32))
    return()
endif()

add_executable(macos_menu_demo examples/macos_menu_demo/main.cpp)
target_link_libraries(macos_menu_demo PRIVATE NovaUI::Win32D2D NovaUI::Core)
novaui_apply_warnings(macos_menu_demo)
add_custom_command(TARGET macos_menu_demo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/examples/macos_menu_demo/assets"
        "$<TARGET_FILE_DIR:macos_menu_demo>/assets"
    COMMENT "Copying macos_menu_demo declarative assets (.nxml / .nss)"
)

add_executable(studio_showcase_demo examples/studio_showcase_demo/main.cpp)
target_link_libraries(studio_showcase_demo PRIVATE NovaUI::Win32D2D NovaUI::Core)
novaui_apply_warnings(studio_showcase_demo)
add_custom_command(TARGET studio_showcase_demo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/examples/studio_showcase_demo/assets"
        "$<TARGET_FILE_DIR:studio_showcase_demo>/studio_assets"
    COMMENT "Copying studio_showcase_demo declarative assets (.nxml / .nss)"
)

set(NOVAUI_SCENARIO_APPS
    01_markdown_reader
    02_code_editor
    03_music_player
    04_video_player
    05_motion_studio
    06_file_manager
    07_settings_center
    08_kanban_board
    09_bi_dashboard
    10_desktop_shell
)
foreach(SCENARIO_NAME IN LISTS NOVAUI_SCENARIO_APPS)
    set(TGT "scenario_${SCENARIO_NAME}")
    add_executable(${TGT} "examples/scenarios/${SCENARIO_NAME}/main.cpp")
    target_include_directories(${TGT} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/examples/scenarios")
    target_link_libraries(${TGT} PRIVATE NovaUI::Runtime)
    novaui_apply_warnings(${TGT})
    if(NOVAUI_BUILD_TESTS)
        add_test(
            NAME "Scenario_${SCENARIO_NAME}"
            COMMAND ${TGT} --capture "${CMAKE_BINARY_DIR}/scenario_captures/${SCENARIO_NAME}.png"
        )
    endif()
endforeach()
