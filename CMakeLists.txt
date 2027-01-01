cmake_minimum_required(VERSION 3.28.3)

add_library(concord STATIC IMPORTED)

set_target_properties(concord PROPERTIES
  IMPORTED_LOCATION "${CMAKE_CURRENT_SOURCE_DIR}/lib/libdiscord.a"
)


project(reflector C)

if (NOT END_INSTANCE)
  message(SEND_ERROR "END_INSTANCE must be defined (cmake . -DEND_INSTANCE=...)")
endif()

file(GLOB REFLECTOR_SRC "mir/*.c" "dependencies/*.c" "src/fileio.c")

add_executable(reflector ${REFLECTOR_SRC})
add_compile_definitions(END_REF_INSTANCE="${END_INSTANCE}" END_REF_SRC_DIR="${CMAKE_CURRENT_SOURCE_DIR}")

target_link_libraries(reflector PRIVATE concord)

target_include_directories(reflector PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/dependencies"
  "${CMAKE_CURRENT_SOURCE_DIR}/include")

set_target_properties(reflector PROPERTIES
  C_STANDARD 23
  C_STANDARD_REQUIRED ON
)

if(MSVC)
  target_compile_options(reflector PRIVATE /W4 /WX)
else()
  target_compile_options(reflector PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()


project(server C)

find_package(CURL REQUIRED)

add_custom_target(
  reflections ALL ${CMAKE_CURRENT_SOURCE_DIR}/reflector
  DEPENDS reflector
  USES_TERMINAL
)

file(GLOB SERVER_SRC "src/*.c" "dependencies/*.c" "ref/*.c" "ref/include/*/*.c")

add_executable(server ${SERVER_SRC})
add_dependencies(server reflections)
add_compile_definitions(ENDIAN_ENGINE)

if (CONCORD_VERBOSE)
  add_compile_definitions(CONCORD_VERBOSE)
endif()

target_link_libraries(server PRIVATE concord CURL::libcurl)

target_include_directories(server PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/dependencies"
  "${CMAKE_CURRENT_SOURCE_DIR}/include"
  "${CMAKE_CURRENT_SOURCE_DIR}/ref/include")

set_target_properties(server PROPERTIES
  C_STANDARD 23
  C_STANDARD_REQUIRED ON
)

if(MSVC)
  target_compile_options(server PRIVATE /W4 /WX)
else()
  target_compile_options(server PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()


enable_testing()
add_subdirectory(test)
