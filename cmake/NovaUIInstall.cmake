# ============================================================================
# NovaUIInstall.cmake — SDK Package Installation & find_package(NovaUI CONFIG)
# ============================================================================
include(CMakePackageConfigHelpers)

configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/NovaUIConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/NovaUIConfig.cmake"
    INSTALL_DESTINATION lib/cmake/NovaUI
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/NovaUIConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)

install(DIRECTORY core/include/     DESTINATION include)
install(DIRECTORY devtools/include/ DESTINATION include)
install(DIRECTORY theme/            DESTINATION share/NovaUI/theme)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/NovaUIConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/NovaUIConfigVersion.cmake"
    DESTINATION lib/cmake/NovaUI
)
