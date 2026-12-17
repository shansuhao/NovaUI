# ============================================================================
# NovaUITests.cmake — Headless & Commercial Integration CTest Suite
# ============================================================================
if(NOT NOVAUI_BUILD_TESTS)
    return()
endif()

enable_testing()

function(novaui_add_test TARGET_NAME SRC_FILE)
    add_executable(${TARGET_NAME} ${SRC_FILE})
    target_link_libraries(${TARGET_NAME} PRIVATE ${ARGN})
    novaui_apply_warnings(${TARGET_NAME})
    add_test(NAME ${TARGET_NAME} COMMAND ${TARGET_NAME})
endfunction()

novaui_add_test(NovaUITests             tests/NovaUITests.cpp             NovaUI::Core)
novaui_add_test(NovaUIV06Tests          tests/NovaUIV06Tests.cpp          NovaUI::Core NovaUI::Headless NovaUI::D3D12 NovaUI::DevTools)
novaui_add_test(NovaUIDiagnosticsTests  tests/NovaUIDiagnosticsTests.cpp  NovaUI::Core)
novaui_add_test(NovaUIV07Tests          tests/NovaUIV07Tests.cpp          NovaUI::Core)
novaui_add_test(NovaUIIOTests           tests/NovaUIIOTests.cpp           NovaUI::IO)
novaui_add_test(NovaUIV10Tests          tests/NovaUIV10Tests.cpp          NovaUI::Core NovaUI::D3D12 NovaUI::DevTools NovaUI::Headless)
novaui_add_test(NovaUIPhase2Tests       tests/NovaUIPhase2Tests.cpp       NovaUI::Core)
novaui_add_test(NovaUIWave1Tests        tests/NovaUIWave1Tests.cpp        NovaUI::Core)
novaui_add_test(NovaUIWave2Tests        tests/NovaUIWave2Tests.cpp        NovaUI::Core)
novaui_add_test(NovaUIWave3Tests        tests/NovaUIWave3Tests.cpp        NovaUI::Core)
novaui_add_test(NovaUIWave4Tests        tests/NovaUIWave4Tests.cpp        NovaUI::Core)
novaui_add_test(NovaUIWave5Tests        tests/NovaUIWave5Tests.cpp        NovaUI::Core)
novaui_add_test(NovaUIAnimationTests    tests/NovaUIAnimationTests.cpp    NovaUI::Core)
novaui_add_test(NovaUIArchitectureTests tests/NovaUIArchitectureTests.cpp NovaUI::Core)

add_executable(NovaUIPhase1Tests tests/NovaUIPhase1Tests.cpp)
target_link_libraries(NovaUIPhase1Tests PRIVATE NovaUI::Core)
if(NOVAUI_BUILD_WIN32_D2D AND WIN32)
    target_link_libraries(NovaUIPhase1Tests PRIVATE NovaUI::Win32D2D)
    target_compile_definitions(NovaUIPhase1Tests PRIVATE NOVAUI_HAS_WIN32_D2D=1)
endif()
novaui_apply_warnings(NovaUIPhase1Tests)
add_test(NAME NovaUIPhase1Tests COMMAND NovaUIPhase1Tests)

if(NOVAUI_BUILD_WIN32_D2D AND WIN32)
    novaui_add_test(NovaUIM3CommercialTests tests/NovaUIM3CommercialTests.cpp NovaUI::Win32D2D NovaUI::Core NovaUI::DevTools)
endif()
