cmake_minimum_required(VERSION 3.28.3)

file(GLOB SERVER_SRCS "../src/*.c")
file(GLOB SERVER_MAIN "../src/main.c")
list(REMOVE_ITEM SERVER_SRCS ${SERVER_MAIN})

file(GLOB DEPS_SRCS "../dependencies/*.c")
file(GLOB REF_SRCS "../ref/*.c" "../ref/include/*/*.c")

function(make_test name)
  add_executable(${name} ${name}.c ${SERVER_SRCS} ${DEPS_SRCS} ${REF_SRCS})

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
endfunction()

make_test(prettify)
