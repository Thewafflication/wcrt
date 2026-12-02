/** @file new.h @brief Microsoft allocation-failure handler interfaces. */

#ifndef WCRT_NEW_H
#define WCRT_NEW_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef int (__cdecl *_PNH)(size_t size);

_PNH __cdecl _set_new_handler(_PNH handler);
_PNH __cdecl _query_new_handler(void);
int __cdecl _set_new_mode(int mode);
int __cdecl _query_new_mode(void);
int __cdecl _callnewh(size_t size);

#ifdef __cplusplus
}
#endif

#endif
