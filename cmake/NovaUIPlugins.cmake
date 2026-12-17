# ============================================================================
# NovaUIPlugins.cmake — Isolated First-Party & Third-Party Wrapper Plugins
# ============================================================================
add_library(NovaUIDiagnosticsPlugin STATIC
    plugins/diagnostics-plugin/src/DiagnosticsPlugin.cpp
)
add_library(NovaUI::Plugin::Diagnostics ALIAS NovaUIDiagnosticsPlugin)
target_include_directories(NovaUIDiagnosticsPlugin PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/plugins/diagnostics-plugin/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(NovaUIDiagnosticsPlugin PUBLIC NovaUI::Core)
novaui_apply_warnings(NovaUIDiagnosticsPlugin)
