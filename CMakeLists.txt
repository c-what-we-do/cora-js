cmake_minimum_required(VERSION 3.31)

project(corajs)

add_library(cora_impl)
target_include_directories(cora_impl PUBLIC "${CORAJS_INCLUDES}")
target_sources(cora_impl
    PRIVATE
    "${CORAJS_SRCS}/common/strs.c"
    "${CORAJS_SRCS}/common/dynarr.c"
    "${CORAJS_SRCS}/frontend/lexer.c"
)

add_executable(cora "${CORAJS_SRCS}/main.c")
target_include_directories(cora PRIVATE "${CORAJS_INCLUDES}")
target_link_libraries(cora PRIVATE cora_impl)
target_compile_options(cora PRIVATE "-Wsign-conversion" "-Wshadow")

if (DEFINED CORAJS_SANITIZER_OPTS)
    target_link_options(cora PRIVATE "-fsanitize=address")
endif ()
