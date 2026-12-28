/*++

    (c) 2017 by Microsoft Corp. All Rights Reserved.

    paldef.h

    Description:
        Platform abstraction layer for linux

    History:

--*/

#pragma once

#include "strsafe.h"


//
// Map RTL functions to KTL equivalents
//
#define RtlInitUnicodeString KtlInitUnicodeString

#define EventRegister KtlEventRegister
#define EventDataDescCreate KtlEventDataDescCreate
#define EventWrite KtlEventWrite
#define CloseHandle KtlCloseHandle
#define SetLastError KtlSetLastError
#define DbgPrintEx KtlDbgPrintEx
#define EventEnabled KtlEventEnabled
#define memcpy_s Ktlmemcpy_s
#define GetModuleFileNameW KtlGetModuleFileNameW
#define GetLastError KtlGetLastError
#define DebugBreak KtlDebugBreak
#define GetCurrentProcess KtlGetCurrentProcess
#define ORClearBits KtlORClearBits
#define ORSetBits KtlORSetBits
#define UuidCreate KtlUuidCreate
#define GetEnvironmentVariableA KtlGetEnvironmentVariableA
#define GetEnvironmentVariableW KtlGetEnvironmentVariableW
#define ExpandEnvironmentStringsA KtlExpandEnvironmentStringsA
#define ExpandEnvironmentStringsW KtlExpandEnvironmentStringsW
#define RtlRandomEx KtlRtlRandomEx
#define VirtualProtect KtlVirtualProtect
#define SymInitialize KtlSymInitialize
#define CaptureStackBackTrace KtlCaptureStackBackTrace
#define SymFromAddr KtlSymFromAddr
#define SymGetLineFromAddr64 KtlSymGetLineFromAddr64

WINBASEAPI VOID WINAPI __int2c(VOID);
ULONG EVNTAPI EventRegister(
        IN LPCGUID ProviderId,
        PENABLECALLBACK EnableCallback,
        PVOID CallbackContext,
        OUT PREGHANDLE RegHandle
);
VOID EventDataDescCreate(
        PEVENT_DATA_DESCRIPTOR EventDataDescriptor,
        VOID const* DataPtr,
        ULONG DataSize
);
ULONG EVNTAPI EventWrite(
        _In_ REGHANDLE RegHandle,
        _In_ PCEVENT_DESCRIPTOR EventDescriptor,
        _In_ ULONG UserDataCount,
        _In_reads_opt_(UserDataCount) PEVENT_DATA_DESCRIPTOR UserData
);
BOOL
CloseHandle(
        IN OUT HANDLE hObject);
VOID
SetLastError(
        IN DWORD dwErrCode);
VOID WINAPI ExitProcess(
        _In_ UINT uExitCode
);
ULONG
DbgPrintEx (
        _In_ ULONG ComponentId,
        _In_ ULONG Level,
        _In_ PCSTR Format,
        ...);
extern "C"
BOOL EventEnabled(
        _In_ REGHANDLE RegHandle,
        _In_ PCEVENT_DESCRIPTOR EventDescriptor
);
errno_t memcpy_s(void *dest, size_t destsz, const void *src, size_t count);
DWORD
GetModuleFileNameW(
        IN HMODULE hModule,
        OUT LPWSTR lpFileName,
        IN DWORD nSize);
DWORD
GetLastError(
        VOID);
VOID
DebugBreak(
        VOID);

HANDLE GetCurrentProcess();
VOID
ORClearBits (
        __in PRTL_BITMAP BitMapHeader,
        __in BIT_NUMBER StartingIndex,
        __in BIT_NUMBER NumberToClear
);
VOID
ORSetBits (
        __in PRTL_BITMAP BitMapHeader,
        __in BIT_NUMBER StartingIndex,
        __in BIT_NUMBER NumberToSet
);
ULONG
RtlNumberOfSetBitsUlongPtr (
        __in ULONG_PTR Target
);
BIT_NUMBER
RtlNumberOfSetBits (
        _In_ PRTL_BITMAP BitMapHeader
);
BOOLEAN
RtlAreBitsClear (
        IN PRTL_BITMAP BitMapHeader,
        IN BIT_NUMBER StartingIndex,
        IN BIT_NUMBER Length
);
BOOLEAN
RtlAreBitsSet (
        IN PRTL_BITMAP BitMapHeader,
        IN BIT_NUMBER StartingIndex,
        IN BIT_NUMBER Length
);
RPC_STATUS
RPC_ENTRY
UuidCreate (
        OUT ::GUID __RPC_FAR * Uuid
);
DWORD GetEnvironmentVariableA(LPCSTR lpName, LPSTR lpBuffer, DWORD nSize);
DWORD GetEnvironmentVariableW(LPCWSTR lpName, LPWSTR lpBuffer, DWORD nSize);
WINBASEAPI
DWORD
WINAPI
ExpandEnvironmentStringsA(
        _In_ LPCSTR lpSrc,
        LPSTR lpDst,
        _In_ DWORD nSize);
WINBASEAPI
DWORD
WINAPI
ExpandEnvironmentStringsW(
        _In_ LPCWSTR lpSrc,
        LPWSTR lpDst,
        _In_ DWORD nSize);

ULONG RtlRandomEx(
        _Inout_ PULONG Seed
);
BOOL WINAPI VirtualProtect(
        _In_  LPVOID lpAddress,
        _In_  SIZE_T dwSize,
        _In_  DWORD  flNewProtect,
        _Out_ PDWORD lpflOldProtect
);
BOOL
SymInitialize(
        _In_ HANDLE hProcess,
        _In_opt_ PCSTR UserSearchPath,
        _In_ BOOL fInvadeProcess
);
USHORT WINAPI CaptureStackBackTrace(
        _In_      ULONG  FramesToSkip,
        _In_      ULONG  FramesToCapture,
        _Out_     PVOID  *BackTrace,
        _Out_opt_ PULONG BackTraceHash
);
BOOL
SymFromAddr(
        __in HANDLE hProcess,
        __in DWORD64 Address,
        __out_opt PDWORD64 Displacement,
        __inout PSYMBOL_INFO Symbol
);
BOOL WINAPI SymGetLineFromAddr64(
        _In_  HANDLE           hProcess,
        _In_  DWORD64          dwAddr,
        _Out_ PDWORD           pdwDisplacement,
        _Out_ PIMAGEHLP_LINE64 Line
);

VOID
KtlInitUnicodeString (
        __out PUNICODE_STRING DestinationString,
        __in_opt PCWSTR SourceString
);
