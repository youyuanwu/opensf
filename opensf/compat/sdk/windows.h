#pragma once

// Source and binary contracts for the Linux build of the Fabric SDK.
// No Windows system calls are provided here.
#include <FabricAbi.h>
#include <sal.h>
#include <winerror.h>
#include <string.h>

#ifdef __cplusplus
#define EXTERN_C extern "C"
#define REFGUID const GUID &
#define REFIID const IID &
#define REFCLSID const CLSID &
extern "C++"
{
inline int IsEqualGUID(REFGUID left, REFGUID right)
{
    return !memcmp(&left, &right, sizeof(GUID));
}
inline int operator==(REFGUID left, REFGUID right)
{
    return IsEqualGUID(left, right);
}
inline int operator!=(REFGUID left, REFGUID right)
{
    return !IsEqualGUID(left, right);
}
}
#else
#define EXTERN_C extern
#define REFGUID const GUID *
#define REFIID const IID *
#define REFCLSID const CLSID *
#endif

#define CONST const
#define TRUE 1
#define FALSE 0
#define IN
#define OUT
#define OPTIONAL
#define UNALIGNED
#define WINAPI __cdecl
#define NTAPI __cdecl
#define CALLBACK __cdecl
#define WINBASEAPI EXTERN_C
#define WINADVAPI EXTERN_C
#define FORCEINLINE inline
#define __forceinline inline
#define DECLSPEC_NOINLINE
#define DECLSPEC_CACHEALIGN __declspec(align(64))
#define __int64 long
#define _int64 long
#define UNREFERENCED_PARAMETER(p) (void)(p)
#define FIELD_OFFSET(type, member) offsetof(type, member)
#define C_ASSERT(expr) static_assert(expr, #expr)

#define interface struct
#define STDMETHODCALLTYPE __cdecl
#define STDMETHODIMP HRESULT STDMETHODCALLTYPE
#define STDMETHODIMP_(type) type STDMETHODCALLTYPE
#define STDMETHOD(method) virtual HRESULT STDMETHODCALLTYPE method
#define STDMETHOD_(type, method) virtual type STDMETHODCALLTYPE method
#define STDAPI EXTERN_C HRESULT STDMETHODCALLTYPE
#define COM_NO_WINDOWS_H
#define DEFINE_GUID(name, ...) EXTERN_C const GUID name
#define IsEqualIID IsEqualGUID

#define INVALID_HANDLE_VALUE ((HANDLE) - 1)
#define INVALID_FILE_ATTRIBUTES ((DWORD) - 1)
#define INFINITE 0xffffffffU
#define MAX_PATH 1024
#define MAXLONG INT32_MAX
#define _I64_MAX INT64_MAX
#define _I64_MIN INT64_MIN
#define _UI64_MAX UINT64_MAX
#define CP_UTF8 65001
#define CP_ACP 0

// Preserve the Unicode symbol names shared by SDK declarations and module importers.
#define GetEnvironmentVariable GetEnvironmentVariableW
#define SetEnvironmentVariable SetEnvironmentVariableW
#define ExpandEnvironmentStrings ExpandEnvironmentStringsW
#define GetCurrentDirectory GetCurrentDirectoryW
#define SetCurrentDirectory SetCurrentDirectoryW
#define GetTempFileName GetTempFileNameW
#define GetTempPath GetTempPathW
#define GetCommandLine GetCommandLineW
#define CreateProcess CreateProcessW
#define CreateFile CreateFileW
#define CopyFile CopyFileW
#define DeleteFile DeleteFileW
#define MoveFileEx MoveFileExW
#define CreateDirectory CreateDirectoryW
#define RemoveDirectory RemoveDirectoryW
#define GetFileAttributes GetFileAttributesW
#define GetFileAttributesEx GetFileAttributesExW
#define SetFileAttributes SetFileAttributesW

#include <FileFlags.h>
#include <FileRecords.h>
