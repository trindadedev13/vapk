cmake_minimum_required(VERSION 3.22)

project(vapk)

set(CMAKE_C_STANDARD 90)


set(SOURCES
  src/main.c
  src/project.c)

add_executable(vapk ${SOURCES})

target_compile_options(vapk
  PRIVATE
  -pedantic
  -pedantic-errors
  -Wall
  -Wextra
  -Werror)

if(CMAKE_BUILD_TYPE STREQUAL Debug)
  target_compile_options(vapk
    PRIVATE
    -fsanitize=address)
  target_link_options(vapk
    PRIVATE
    -fsanitize=address)
endif()

add_subdirectory(libyaml)

target_link_libraries(vapk
  PRIVATE
  yaml)

target_include_directories(vapk
  PRIVATE
  include/)
