cmake_minimum_required(VERSION 3.21)

# vcpkg toolchain dosyasını ayarla (project'ten önce olmalı)
if(NOT DEFINED CMAKE_TOOLCHAIN_FILE)
    set(CMAKE_TOOLCHAIN_FILE "${CMAKE_CURRENT_SOURCE_DIR}/vcpkg/scripts/buildsystems/vcpkg.cmake"
        CACHE STRING "Vcpkg toolchain file")
endif()

project(LidarProject)

# C++ standardını ayarla
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# SFML'i bul
find_package(SFML COMPONENTS Graphics Window System CONFIG REQUIRED)

# Try to find libcurl for cross-platform HTTP downloads. This is optional —
# if found we add a compile definition so the code uses libcurl; otherwise
# the code falls back to the Windows API download helper.
find_package(CURL)

find_package(CURL REQUIRED)
target_link_libraries(LidarProject PRIVATE CURL::libcurl)

# Executable oluştur
add_executable(LidarProject main.cpp)

# SFML kütüphanelerini bağla
target_link_libraries(LidarProject PRIVATE 
    SFML::Graphics 
    SFML::Window 
    SFML::System
)

if (CURL_FOUND)
    message(STATUS "Found libcurl: ${CURL_VERSION}")
    target_link_libraries(LidarProject PRIVATE CURL::libcurl)
    target_compile_definitions(LidarProject PRIVATE USE_LIBCURL=1)
else()
    message(STATUS "libcurl not found — build will use platform fallback for downloads")
endif()

# Windows'ta konsol penceresini gizlemek için (isteğe bağlı)
if(WIN32)
    set_target_properties(LidarProject PROPERTIES WIN32_EXECUTABLE FALSE)
endif()

add_custom_command(TARGET LidarProject POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/scan_data_NaN.toml
        $<TARGET_FILE_DIR:LidarProject>/scan_data_NaN.toml
    COMMAND ${CMAKE_COMMAND} -E make_directory
        $<TARGET_FILE_DIR:LidarProject>/toml_files
)

file(GLOB PROJECT_TOML_FILES "${CMAKE_SOURCE_DIR}/toml_files/*.toml")

foreach(TOML_FILE ${PROJECT_TOML_FILES})
    get_filename_component(TOML_BASENAME "${TOML_FILE}" NAME)
    add_custom_command(TARGET LidarProject POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${TOML_FILE}"
            "$<TARGET_FILE_DIR:LidarProject>/toml_files/${TOML_BASENAME}"
    )
endforeach()