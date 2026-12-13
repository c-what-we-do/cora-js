#pragma once

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>



#define CORA_INLINE static inline

#define CORA_PANIC(MSG)\
do {\
    fprintf(stderr, "Panic ~ %s:%d: %s\n", __FILE_NAME__, __LINE__, MSG);\
    exit(1);\
} while (0)\
\

#define CORA_CALLOC(TYPE, N, BUF_NAME, ERR_MSG)\
TYPE* BUF_NAME = calloc((size_t)N, sizeof(TYPE));\
if (!BUF_NAME) {\
    CORA_PANIC(ERR_MSG);\
}\
\

typedef void(*cora_deleter_t)(void* p);
