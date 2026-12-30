cmake_minimum_required(VERSION 3.31)

project(corajs)

add_library(cora_impl)
target_include_directories(cora_impl PUBLIC "${CORAJS_INCLUDES}")
target_sources(cora_impl
    PRIVATE
    "${CORAJS_SRCS}/common/strs.c"
    "${CORAJS_SRCS}/common/dynarr.c"
    "${CORAJS_SRCS}/frontend/lexer.c"
    "${CORAJS_SRCS}/frontend/ast.c"
    "${CORAJS_SRCS}/frontend/parser.c"
    "${CORAJS_SRCS}/frontend/bcc.c"
    "${CORAJS_SRCS}/runtime/resource_pool.c"
    "${CORAJS_SRCS}/runtime/shape_manager.c"
    "${CORAJS_SRCS}/runtime/js_string.c"
    "${CORAJS_SRCS}/runtime/js_object.c"
    "${CORAJS_SRCS}/runtime/bytecode.c"
)

if (DEFINED CORAJS_ENABLE_RUNTIME_DIAGNOSIS)
    target_compile_definitions(cora_impl PRIVATE "CORAJS_ENABLE_RUNTIME_DIAGNOSIS")
endif ()

add_executable(cora "${CORAJS_SRCS}/main.c")
target_include_directories(cora PRIVATE "${CORAJS_INCLUDES}")
target_link_libraries(cora PRIVATE cora_impl m)
target_compile_options(cora PRIVATE "-Wsign-conversion" "-Wshadow")

if (DEFINED CORAJS_SANITIZER_OPTS)
    target_link_options(cora PRIVATE "-fsanitize=address")
endif ()

if (DEFINED CORAJS_ENABLE_RUNTIME_DIAGNOSIS)
    target_compile_definitions(cora PRIVATE "CORAJS_ENABLE_RUNTIME_DIAGNOSIS")
endif ()
