#pragma once

#define OPENSF_KTL_ABI
#define __PLACEMENT_NEW_INLINE

#include <Unknwn.h>
#include "KtlRecords.h"
#include <ntstatus.h>
#include <winbase.h>
#include <windef.h>
#include <synchapi.h>
#include <winsock2.h>
#include <wincrypt.h>
#include <security.h>
#include <evntprov.h>
#include <perflib.h>
#include <winperf.h>
#include <strsafe.h>
#include <objidl.h>
#include <intsafe.h>
#include <IntrusiveLinks.h>
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

#define __annotation(...) ((void)0)
#define DbgRaiseAssertionFailure() __builtin_debugtrap()
#if DBG
#define NT_ASSERT(expr) ((expr) ? TRUE : (DbgRaiseAssertionFailure(), FALSE))
#else
#define NT_ASSERT(expr) ((void)0)
#endif
#define _ASSERTE(expr) assert(expr)
#define ASSERT(expr) assert(expr)
#define _ReturnAddress() __builtin_return_address(0)
#define MAXULONGLONG UINT64_MAX
#define MAXULONG32 UINT32_MAX
#define MAXLONG32 INT32_MAX
#define MAXULONG64 UINT64_MAX
#define MAXLONG64 INT64_MAX
#define MINLONG64 INT64_MIN
#define MAXUINT UINT32_MAX
#define MAXINT INT32_MAX
#define SIZE_T_MAX SIZE_MAX
#define LONG64_MIN INT64_MIN
#define LONG64_MAX INT64_MAX
#define BYTE_MAX UINT8_MAX
#define EVNTAPI
#define STRSAFEAPI EXTERN_C HRESULT
#define LWSTDAPI_(type) type
#define __reserved
#define VOID void
#define DPFLTR_DEFAULT_ID 99
#define EVENT_ALL_ACCESS (STANDARD_RIGHTS_REQUIRED | SYNCHRONIZE | 3)
#define CONTAINING_RECORD(address, type, field) ((type *)((char *)(address) - offsetof(type, field)))
#define InitializeObjectAttributes(p, n, a, r, s) \
    (*(p) = OBJECT_ATTRIBUTES{sizeof(OBJECT_ATTRIBUTES), (r), (n), (a), (s), nullptr})
#define ARGUMENT_PRESENT(p) ((p) != nullptr)
