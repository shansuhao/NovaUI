# ============================================================================
# NovaUIWidgets.cmake — NovaUIC Compiler & Single-Process Batch Codegen Pipeline
# ============================================================================
add_executable(NovaUIC tools/NovaUIC/main.cpp)
target_link_libraries(NovaUIC PRIVATE pugixml::pugixml)
novaui_apply_warnings(NovaUIC)

set(NOVAUI_GEN_DIR "${CMAKE_BINARY_DIR}/generated")

# Auto-discover all declarative widget manifests (Zero manual edits when adding widgets!)
file(GLOB_RECURSE NOVAUI_WIDGET_MANIFESTS
    CONFIGURE_DEPENDS
    RELATIVE "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/core/widgets/*.ui"
)
list(SORT NOVAUI_WIDGET_MANIFESTS)

set(NOVAUI_GENERATED_WIDGET_HEADERS "")
set(NOVAUI_GENERATED_WIDGET_SOURCES "")
set(NOVAUI_BATCH_UI_ARGS "")
set(NOVAUI_BATCH_DEPENDS NovaUIC)

foreach(UI_REL_PATH IN LISTS NOVAUI_WIDGET_MANIFESTS)
    get_filename_component(WIDGET_NAME "${UI_REL_PATH}" NAME_WE)
    get_filename_component(WIDGET_DIR "${UI_REL_PATH}" DIRECTORY)
    set(UI_ABS "${CMAKE_CURRENT_SOURCE_DIR}/${UI_REL_PATH}")
    set(NXML_ABS "${CMAKE_CURRENT_SOURCE_DIR}/${WIDGET_DIR}/${WIDGET_NAME}.nxml")
    set(NSS_ABS "${CMAKE_CURRENT_SOURCE_DIR}/${WIDGET_DIR}/${WIDGET_NAME}.nss")
    list(APPEND NOVAUI_GENERATED_WIDGET_HEADERS "${NOVAUI_GEN_DIR}/NovaUI3/Widgets/${WIDGET_NAME}.gen.hpp")
    list(APPEND NOVAUI_GENERATED_WIDGET_SOURCES "${NOVAUI_GEN_DIR}/src/${WIDGET_NAME}.gen.cpp")
    list(APPEND NOVAUI_BATCH_UI_ARGS "${UI_ABS}")
    list(APPEND NOVAUI_BATCH_DEPENDS "${UI_ABS}" "${NXML_ABS}" "${NSS_ABS}")
endforeach()

set(NOVAUI_GENERATED_ANCHORS "${NOVAUI_GEN_DIR}/src/WidgetAutoAnchors.gen.cpp")
list(APPEND NOVAUI_GENERATED_WIDGET_SOURCES "${NOVAUI_GENERATED_ANCHORS}")

add_custom_command(
    OUTPUT ${NOVAUI_GENERATED_WIDGET_HEADERS} ${NOVAUI_GENERATED_WIDGET_SOURCES}
    COMMAND $<TARGET_FILE:NovaUIC>
        --batch
        --out-hpp-dir "${NOVAUI_GEN_DIR}/NovaUI3/Widgets"
        --out-cpp-dir "${NOVAUI_GEN_DIR}/src"
        ${NOVAUI_BATCH_UI_ARGS}
    DEPENDS ${NOVAUI_BATCH_DEPENDS}
    COMMENT "[NovaUIC] Batch generating all widget .gen.hpp + .gen.cpp manifests"
    VERBATIM
)

add_custom_target(NovaUIC_Gen DEPENDS ${NOVAUI_GENERATED_WIDGET_HEADERS} ${NOVAUI_GENERATED_WIDGET_SOURCES})
