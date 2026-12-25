// The program's allocation functions, and what they saw.
#pragma once
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif
extern long own_given, own_taken, own_foreign;   // blocks handed out, given back, and given back that are not ours
int own_block(const void* p);                    // whether a block is one of ours
#ifdef __cplusplus
}
#endif
