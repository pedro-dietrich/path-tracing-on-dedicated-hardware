# Requests minimum CMake version
cmake_minimum_required(VERSION 3.31)

# Application project
project(PathTracing)
# Application name
set(PATH_TRACING path_tracing)

# Defines language version to C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Searches for the Meltdown Engine library and others
find_package(meltdown)
find_package(imgui REQUIRED)

# Resources directory
set(RESOURCES_DIR "${CMAKE_SOURCE_DIR}/resources")
# Shaders directories
set(SOURCE_SHADERS_DIR "src/Shaders")
set(COMPILED_SHADERS_DIR "${RESOURCES_DIR}/shaders")
# Compiled shaders list
set(SHADER_OUTPUTS "")

# Searches shaders source code files and compiles them
file(
    GLOB_RECURSE SHADER_SRC_FILES CONFIGURE_DEPENDS
    "${SOURCE_SHADERS_DIR}/**.vert"
    "${SOURCE_SHADERS_DIR}/**.frag"
    "${SOURCE_SHADERS_DIR}/**.comp"
    "${SOURCE_SHADERS_DIR}/**.rgen"
    "${SOURCE_SHADERS_DIR}/**.rmiss"
    "${SOURCE_SHADERS_DIR}/**.rahit"
    "${SOURCE_SHADERS_DIR}/**.rchit"
    "${SOURCE_SHADERS_DIR}/**.rint"
    "${SOURCE_SHADERS_DIR}/**.rcall"
)
foreach(SHADER_SRC_FILE IN LISTS SHADER_SRC_FILES)
    get_filename_component(SHADER_NAME ${SHADER_SRC_FILE} NAME)
    set(SHADER_OUTPUT "${COMPILED_SHADERS_DIR}/${SHADER_NAME}.spv")
    set(SHADER_DEPENDENCY_FILE "${CMAKE_CURRENT_BINARY_DIR}/${SHADER_NAME}.d")

    add_custom_command(
        OUTPUT ${SHADER_OUTPUT}
        COMMAND glslc -O --target-env=vulkan1.3 -MD -MF "${SHADER_DEPENDENCY_FILE}" -MT "${SHADER_OUTPUT}" "${SHADER_SRC_FILE}" -o "${SHADER_OUTPUT}"
        DEPFILE "${SHADER_DEPENDENCY_FILE}"
        DEPENDS ${SHADER_SRC_FILE}
        COMMENT "[PATH TRACING APP] Compiled shader: ${SHADER_NAME}"
        VERBATIM
    )
    list(APPEND SHADER_OUTPUTS ${SHADER_OUTPUT})
endforeach()
add_custom_target(SHADERS DEPENDS ${SHADER_OUTPUTS})

# Gathers source files (.cpp) to be compiled
file(GLOB_RECURSE APP_SRC_FILES "src/**.cpp")

# Creates a window only application (no terminal) for Windows on release builds
if(WIN32 AND CMAKE_BUILD_TYPE MATCHES "^(Release|MinSizeRel)$")
	add_executable(${PATH_TRACING} WIN32 ${APP_SRC_FILES})
	add_compile_definitions(${PATH_TRACING} PRIVATE MTD_APP_WINDOW_ONLY)
else()
	add_executable(${PATH_TRACING} ${APP_SRC_FILES})
endif()

# The application depends on the shaders compilation
add_dependencies(${PATH_TRACING} SHADERS)

# Configures the Meltdown library
target_link_libraries(${PATH_TRACING} PRIVATE meltdown imgui::imgui)

# Copies DLL files when necessary
if(WIN32 AND MTD_SHARED_LIB)
	add_custom_command(
		TARGET ${PATH_TRACING}
		POST_BUILD
		COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_RUNTIME_DLLS:${PATH_TRACING}> $<TARGET_FILE_DIR:${PATH_TRACING}>
		COMMAND_EXPAND_LISTS
	)
endif()

# Copies the selected files to the install location
install(TARGETS ${PATH_TRACING} DESTINATION .)
