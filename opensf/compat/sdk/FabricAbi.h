// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <opensf/guid.h>

// The Linux SDK uses LP64 native long for its 64-bit fields, but a 32-bit LONG.
typedef void VOID;
typedef int LONG;
typedef unsigned int ULONG;
typedef long LONGLONG, *PLONGLONG;
typedef unsigned long ULONGLONG;
typedef ULONGLONG DWORD64;
typedef ULONGLONG *PULONGLONG;
typedef ULONG *PULONG;
typedef short SHORT;
typedef unsigned short USHORT;
typedef unsigned char UCHAR;
typedef UCHAR *PUCHAR;
typedef unsigned int DWORD;
typedef int BOOL;
typedef unsigned char BYTE, byte;
typedef unsigned short WORD;
typedef double DOUBLE;
typedef BOOL *PBOOL;
typedef BYTE *PBYTE;
typedef LONG *PLONG;
typedef DWORD *PDWORD;
typedef DWORD *LPDWORD;
typedef void *PVOID;
typedef void *LPVOID;
typedef const void *LPCVOID;
typedef int INT;
typedef unsigned int UINT;
typedef BYTE BOOLEAN;
typedef signed int INT32;
typedef unsigned long UINT64;
typedef unsigned int ULONG32;
typedef unsigned long ULONG64;
typedef signed long LONG64;
typedef long LONG_PTR;
typedef unsigned long ULONG_PTR;
typedef ULONG_PTR SIZE_T;
typedef wchar_t WCHAR;
typedef WCHAR *PWCHAR;
typedef WCHAR *LPWSTR, *PWSTR;
typedef const WCHAR *LPCWSTR, *PCWSTR;
typedef char CHAR;
typedef CHAR *PCHAR;
typedef CHAR *LPSTR;
typedef const CHAR *LPCSTR;
typedef VOID *HANDLE;
typedef HANDLE *PHANDLE;
typedef HANDLE HMODULE;
typedef LONG HRESULT;
typedef LONG NTSTATUS;
typedef union _LARGE_INTEGER {
    struct
    {
        DWORD LowPart;
        LONG HighPart;
    };
    struct
    {
        DWORD LowPart;
        LONG HighPart;
    } u;
    LONGLONG QuadPart;
} LARGE_INTEGER, *PLARGE_INTEGER;
typedef opensf_guid GUID;
typedef struct _FILETIME
{
    DWORD dwLowDateTime;
    DWORD dwHighDateTime;
} FILETIME, *LPFILETIME;
typedef struct _SYSTEMTIME
{
    WORD wYear;
    WORD wMonth;
    WORD wDayOfWeek;
    WORD wDay;
    WORD wHour;
    WORD wMinute;
    WORD wSecond;
    WORD wMilliseconds;
} SYSTEMTIME;
typedef union _NET_LUID_LH {
    ULONG64 Value;
    struct
    {
        ULONG64 Reserved : 24;
        ULONG64 NetLuidIndex : 24;
        ULONG64 IfType : 16;
    } Info;
} NET_LUID_LH;
typedef NET_LUID_LH NET_LUID;
typedef PVOID PSID;

typedef GUID IID;
typedef GUID CLSID;
typedef union _ULARGE_INTEGER {
    struct
    {
        DWORD LowPart;
        DWORD HighPart;
    };
    ULONGLONG QuadPart;
} ULARGE_INTEGER;
typedef WCHAR OLECHAR;
typedef OLECHAR *LPOLESTR;
typedef LPVOID PSECURITY_DESCRIPTOR;

#define __IID_DEFINED__
#define CLSID_DEFINED
#ifdef __cplusplus
static_assert(sizeof(WCHAR) == 2 && sizeof(LONG) == 4 && sizeof(LONGLONG) == 8);
static_assert(sizeof(FILETIME) == 8 && sizeof(LARGE_INTEGER) == 8);
#endif
