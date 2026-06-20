cmake_minimum_required(VERSION 3.15)
project(ClothSimulation VERSION 1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(APPLE)
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "Build architectures for Mac OS X" FORCE)
    set(CMAKE_MACOSX_RPATH 1)
endif()

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

find_package(OpenGL REQUIRED)

find_package(glfw3 QUIET)
if(NOT glfw3_FOUND)
    message(STATUS "GLFW3 not found via find_package. Please install it:")
    message(STATUS "  Windows (vcpkg):  vcpkg install glfw3:x64-windows")
    message(STATUS "  Windows (choco):  choco install glfw3")
    message(STATUS "  macOS (Homebrew): brew install glfw")
    message(STATUS "  Linux (apt):      sudo apt install libglfw3-dev")
endif()

set(GLAD_SOURCES "")
set(GLAD_INCLUDE_DIRS "")

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/deps/glad/include/glad/gl.h" AND
   EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/deps/glad/src/gl.c")
    message(STATUS "Using bundled GLAD from deps/glad/")
    set(GLAD_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/deps/glad/src/gl.c")
    set(GLAD_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/deps/glad/include")
elseif(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/deps/glad/include/glad/glad.h" AND
       EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/deps/glad/src/glad.c")
    message(STATUS "Using bundled GLAD (legacy) from deps/glad/")
    set(GLAD_SOURCES "${CMAKE_CURRENT_SOURCE_DIR}/deps/glad/src/glad.c")
    set(GLAD_INCLUDE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}/deps/glad/include")
else()
    find_package(glad CONFIG QUIET)
    if(glad_FOUND)
        message(STATUS "Using system-installed GLAD")
        set(GLAD_LINK_LIBS glad::glad)
    else()
        message(WARNING "GLAD not found! You have two options:")
        message(WARNING "  Option A) Install via vcpkg: vcpkg install glad:x64-windows")
        message(WARNING "  Option B) Generate and place files in deps/glad/")
        message(WARNING "             See scripts/generate_glad.* for instructions")
    endif()
endif()

add_executable(${PROJECT_NAME}
    src/main.cpp
    src/PhysicsEngine.cpp
    src/Renderer.cpp
    ${GLAD_SOURCES}
)

target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${GLAD_INCLUDE_DIRS}
)

target_link_libraries(${PROJECT_NAME} PRIVATE
    OpenGL::GL
    ${GLAD_LINK_LIBS}
)

if(TARGET glfw)
    target_link_libraries(${PROJECT_NAME} PRIVATE glfw)
elseif(TARGET glfw3)
    target_link_libraries(${PROJECT_NAME} PRIVATE glfw3)
else()
    find_library(GLFW_LIBRARY NAMES glfw glfw3)
    if(GLFW_LIBRARY)
        target_link_libraries(${PROJECT_NAME} PRIVATE ${GLFW_LIBRARY})
    endif()
endif()

if(WIN32)
    target_link_libraries(${PROJECT_NAME} PRIVATE opengl32 gdi32 user32 kernel32)
elseif(APPLE)
    target_link_libraries(${PROJECT_NAME} PRIVATE
        "-framework Cocoa"
        "-framework IOKit"
        "-framework CoreVideo"
        "-framework CoreFoundation"
    )
endif()

if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4)
    set_target_properties(${PROJECT_NAME} PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/shaders"
        "$<TARGET_FILE_DIR:${PROJECT_NAME}>/shaders"
)
