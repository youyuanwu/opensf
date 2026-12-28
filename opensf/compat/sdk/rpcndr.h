#pragma once

#include <rpc.h>

#define __RPCNDR_H_VERSION__ 500
#define DECLSPEC_UUID(id) __declspec(uuid(id))
#define MIDL_INTERFACE(id) struct DECLSPEC_UUID(id)
#define EXTERN_GUID(name, a, b, c, ...)                                                                      \
    EXTERN_C const IID __attribute__((weak)) name = {a, b, c, {__VA_ARGS__}}
