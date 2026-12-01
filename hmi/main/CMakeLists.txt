file(GLOB_RECURSE HMI_SRCS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/ui/fonts/*.c")

idf_component_register(
    SRCS ${HMI_SRCS}
    INCLUDE_DIRS "."
    REQUIRES driver esp_lcd esp_timer usb)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-missing-field-initializers)
