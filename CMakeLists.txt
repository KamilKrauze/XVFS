cmake_minimum_required(VERSION 3.27)

IF(WIN32)
  # Temporary as current dev system
  # has Clang compiler installed
  # due to disk constraints.
  set(CMAKE_C_COMPILER "clang")
  set(CMAKE_CXX_COMPILER "clang++")
ENDIF()

project(XVFS LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

file(GLOB_RECURSE SOURCE_FILES CONFIGURE_DEPENDS
"${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
"${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
)

file(GLOB_RECURSE HEADER_FILES CONFIGURE_DEPENDS
"${CMAKE_CURRENT_SOURCE_DIR}/include/*.h"
"${CMAKE_CURRENT_SOURCE_DIR}/include/*.hpp"
)

message(TRACE "Project sources list: ${SOURCE_FILES}")
message(TRACE "Project headers list: ${HEADER_FILES}")

message(TRACE "Project source directory: ${CMAKE_CURRENT_SOURCE_DIR}")

add_library(XVFS STATIC
${SOURCE_FILES}
${HEADER_FILES}
)

target_include_directories(XVFS
PUBLIC
${CMAKE_CURRENT_SOURCE_DIR}/include/
)

add_subdirectory(test)
