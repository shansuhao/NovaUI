# ============================================================================
# NovaUICore.cmake — Platform- & Graphics-API-Agnostic UI Kernel + IO Engine
# Strictly ZERO <Windows.h>, ZERO D2D, ZERO D3D12
# ============================================================================
file(GLOB_RECURSE NOVAUI_CORE_SOURCES
    CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/core/src/*.cpp"
)
list(SORT NOVAUI_CORE_SOURCES)

add_library(NovaUICore STATIC
    ${NOVAUI_GENERATED_WIDGET_HEADERS}
    ${NOVAUI_GENERATED_WIDGET_SOURCES}
    ${NOVAUI_CORE_SOURCES}
)
add_library(NovaUI::Core ALIAS NovaUICore)
add_library(NovaUI3 ALIAS NovaUICore)

target_include_directories(NovaUICore PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/core/include>
    $<BUILD_INTERFACE:${NOVAUI_GEN_DIR}>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(NovaUICore PUBLIC pugixml::pugixml yoga::yogacore)

if(NOVAUI_BUILD_PROFILE STREQUAL "Debug")
    target_compile_definitions(NovaUICore PUBLIC NOVAUI_ACTIVE_PROFILE=0)
elseif(NOVAUI_BUILD_PROFILE STREQUAL "Beta")
    target_compile_definitions(NovaUICore PUBLIC NOVAUI_ACTIVE_PROFILE=1)
elseif(NOVAUI_BUILD_PROFILE STREQUAL "Release")
    target_compile_definitions(NovaUICore PUBLIC NOVAUI_ACTIVE_PROFILE=2)
elseif(NOVAUI_BUILD_PROFILE STREQUAL "Production")
    target_compile_definitions(NovaUICore PUBLIC NOVAUI_ACTIVE_PROFILE=3)
else()
    target_compile_definitions(NovaUICore PUBLIC
        $<$<CONFIG:Debug>:NOVAUI_ACTIVE_PROFILE=0>
        $<$<CONFIG:RelWithDebInfo>:NOVAUI_ACTIVE_PROFILE=1>
        $<$<CONFIG:Release>:NOVAUI_ACTIVE_PROFILE=2>
        $<$<CONFIG:MinSizeRel>:NOVAUI_ACTIVE_PROFILE=3>
    )
endif()
novaui_apply_warnings(NovaUICore)

# Independent External Input/Output Device Engine (Gamepads, HID, Serial, MIDI)
add_library(NovaUIIO STATIC io/src/IOEngine.cpp)
add_library(NovaUI::IO ALIAS NovaUIIO)
target_include_directories(NovaUIIO PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/io/include>
    $<INSTALL_INTERFACE:include>
)
novaui_apply_warnings(NovaUIIO)
