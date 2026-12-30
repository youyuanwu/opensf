#pragma once

// Source and binary contracts for the Linux build of the Fabric SDK.
// No Windows system calls are provided here.
#include <ComMethods.h>
#include <HandleValues.h>
#include <sal.h>
#include <winerror.h>

#ifdef __cplusplus
#define EXTERN_C extern "C"
#else
#define EXTERN_C extern
#endif

#define WINAPI __cdecl

#define interface struct
#define COM_NO_WINDOWS_H

#define INVALID_FILE_ATTRIBUTES ((DWORD) - 1)
#define MAX_PATH 1024
#define MAXLONG INT32_MAX
