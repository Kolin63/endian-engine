cmake_minimum_required(VERSION 3.28.3)

file(GLOB SERVER "../src")
file(GLOB SERVER_SRCS "${SERVER}/*.c")
file(GLOB SERVER_MAIN "${SERVER}/main.c")
list(REMOVE_ITEM SERVER_SRCS ${SERVER_MAIN})

file(GLOB DEPS_SRCS "../dependencies/*.c")
file(GLOB REF_SRCS "../ref/*.c" "../ref/include/*/*.c")

function(make_test name)
  add_executable(${name} ${name}.c "${SERVER}/fileio.c" ${DEPS_SRCS})

  target_include_directories(${name} PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/../dependencies"
    "${CMAKE_CURRENT_SOURCE_DIR}/../include"
    "${CMAKE_CURRENT_SOURCE_DIR}/../ref/include")

  target_link_libraries(${name} PRIVATE concord CURL::libcurl)

  add_test(NAME ${name} COMMAND ${name})

  set_target_properties(${name} PROPERTIES
    C_STANDARD 23
    C_STANDARD_REQUIRED ON
  )

  if(MSVC)
    target_compile_options(${name} PRIVATE /W4 /WX)
  else()
    target_compile_options(${name} PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
endfunction()

make_test(prettify)
