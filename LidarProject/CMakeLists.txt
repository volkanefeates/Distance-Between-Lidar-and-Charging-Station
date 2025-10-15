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

# Executable oluştur
add_executable(LidarProject main.cpp)

# SFML kütüphanelerini bağla
target_link_libraries(LidarProject PRIVATE 
    SFML::Graphics 
    SFML::Window 
    SFML::System
)

# Windows'ta konsol penceresini gizlemek için (isteğe bağlı)
if(WIN32)
    set_target_properties(LidarProject PROPERTIES WIN32_EXECUTABLE FALSE)
endif()
