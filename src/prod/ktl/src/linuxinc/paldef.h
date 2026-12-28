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
#define NtQuerySystemInformation KtlNtQuerySystemInformation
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
#define NtQueryVolumeInformationFile KtlNtQueryVolumeInformationFile
#define NtOpenDirectoryObject KtlNtOpenDirectoryObject
#define NtOpenSymbolicLinkObject KtlNtOpenSymbolicLinkObject
#define NtQuerySymbolicLinkObject KtlNtQuerySymbolicLinkObject
#define NtQueryDirectoryObject KtlNtQueryDirectoryObject
#define WriteFile KtlWriteFile
#define ReadFile KtlReadFile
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
#define NtCreateFile KtlNtCreateFile
#define NtDeleteFile KtlNtDeleteFile
#define NtClose KtlNtClose
#define NtOpenFile KtlNtOpenFile
#define NtQueryInformationFile KtlNtQueryInformationFile
#define NtQueryFullAttributesFile KtlNtQueryFullAttributesFile
#define NtSetInformationFile KtlNtSetInformationFile
#define NtFsControlFile KtlNtFsControlFile
#define NtDeviceIoControlFile KtlNtDeviceIoControlFile
#define NtWriteFile KtlNtWriteFile
#define NtReadFile KtlNtReadFile
#define NtFlushBuffersFile KtlNtFlushBuffersFile
#define NtWaitForSingleObject KtlNtWaitForSingleObject
#define NtQueryDirectoryFile KtlNtQueryDirectoryFile
#define NtCreateEvent KtlNtCreateEvent
#define WriteFileGather KtlWriteFileGather
#define ReadFileScatter KtlReadFileScatter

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
NTSTATUS
NTAPI
NtQuerySystemInformation(
        _In_ SYSTEM_INFORMATION_CLASS SystemInformationClass,
        _Out_ PVOID SystemInformation,
        _In_ ULONG SystemInformationLength,
        _Out_ PULONG ReturnLength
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
NTSTATUS NtQueryVolumeInformationFile(
        _In_  HANDLE               FileHandle,
        _Out_ PIO_STATUS_BLOCK     IoStatusBlock,
        _Out_ PVOID                FsInformation,
        _In_  ULONG                Length,
        _In_  FS_INFORMATION_CLASS FsInformationClass
);
NTSTATUS WINAPI NtOpenDirectoryObject(
        _Out_ PHANDLE            DirectoryHandle,
        _In_  ACCESS_MASK        DesiredAccess,
        _In_  POBJECT_ATTRIBUTES ObjectAttributes
);
NTSTATUS WINAPI NtOpenSymbolicLinkObject(
        _Out_ PHANDLE            LinkHandle,
        _In_  ACCESS_MASK        DesiredAccess,
        _In_  POBJECT_ATTRIBUTES ObjectAttributes
);
NTSTATUS WINAPI NtQuerySymbolicLinkObject(
        _In_      HANDLE          LinkHandle,
        _Inout_   PUNICODE_STRING LinkTarget,
        _Out_opt_ PULONG          ReturnedLength
);
NTSTATUS WINAPI NtQueryDirectoryObject(
        _In_      HANDLE  DirectoryHandle,
        _Out_opt_ PVOID   Buffer,
        _In_      ULONG   Length,
        _In_      BOOLEAN ReturnSingleEntry,
        _In_      BOOLEAN RestartScan,
        _Inout_   PULONG  Context,
        _Out_opt_ PULONG  ReturnLength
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

NTSTATUS NtCreateFile(
        _Out_    PHANDLE            FileHandle,
        _In_     ACCESS_MASK        DesiredAccess,
        _In_     POBJECT_ATTRIBUTES ObjectAttributes,
        _Out_    PIO_STATUS_BLOCK   IoStatusBlock,
        _In_opt_ PLARGE_INTEGER     AllocationSize,
        _In_     ULONG              FileAttributes,
        _In_     ULONG              ShareAccess,
        _In_     ULONG              CreateDisposition,
        _In_     ULONG              CreateOptions,
        _In_     PVOID              EaBuffer,
        _In_     ULONG              EaLength
);
NTSTATUS NtDeleteFile(
        _In_ POBJECT_ATTRIBUTES ObjectAttributes
);
NTSTATUS WINAPI NtClose(
        _In_ HANDLE Handle
);
NTSTATUS NtOpenFile(
        _Out_ PHANDLE            FileHandle,
        _In_  ACCESS_MASK        DesiredAccess,
        _In_  POBJECT_ATTRIBUTES ObjectAttributes,
        _Out_ PIO_STATUS_BLOCK   IoStatusBlock,
        _In_  ULONG              ShareAccess,
        _In_  ULONG              OpenOptions
);
NTSTATUS NtQueryInformationFile(
        _In_  HANDLE                 FileHandle,
        _Out_ PIO_STATUS_BLOCK       IoStatusBlock,
        _Out_ PVOID                  FileInformation,
        _In_  ULONG                  Length,
        _In_  FILE_INFORMATION_CLASS FileInformationClass
);
NTSTATUS NtQueryFullAttributesFile(
        _In_  POBJECT_ATTRIBUTES             ObjectAttributes,
        _Out_ PFILE_NETWORK_OPEN_INFORMATION FileInformation
);
NTSTATUS NtSetInformationFile(
        _In_  HANDLE                 FileHandle,
        _Out_ PIO_STATUS_BLOCK       IoStatusBlock,
        _In_  PVOID                  FileInformation,
        _In_  ULONG                  Length,
        _In_  FILE_INFORMATION_CLASS FileInformationClass
);
NTSTATUS NtFsControlFile(
        _In_      HANDLE           FileHandle,
        _In_opt_  HANDLE           Event,
        _In_opt_  PIO_APC_ROUTINE  ApcRoutine,
        _In_opt_  PVOID            ApcContext,
        _Out_     PIO_STATUS_BLOCK IoStatusBlock,
        _In_      ULONG            FsControlCode,
        _In_opt_  PVOID            InputBuffer,
        _In_      ULONG            InputBufferLength,
        _Out_opt_ PVOID            OutputBuffer,
        _In_      ULONG            OutputBufferLength
);
NTSTATUS WINAPI NtDeviceIoControlFile(
        _In_  HANDLE           FileHandle,
        _In_  HANDLE           Event,
        _In_  PIO_APC_ROUTINE  ApcRoutine,
        _In_  PVOID            ApcContext,
        _Out_ PIO_STATUS_BLOCK IoStatusBlock,
        _In_  ULONG            IoControlCode,
        _In_  PVOID            InputBuffer,
        _In_  ULONG            InputBufferLength,
        _Out_ PVOID            OutputBuffer,
        _In_  ULONG            OutputBufferLength
);
NTSTATUS NtWriteFile(
        _In_     HANDLE           FileHandle,
        _In_opt_ HANDLE           Event,
        _In_opt_ PIO_APC_ROUTINE  ApcRoutine,
        _In_opt_ PVOID            ApcContext,
        _Out_    PIO_STATUS_BLOCK IoStatusBlock,
        _In_     PVOID            Buffer,
        _In_     ULONG            Length,
        _In_opt_ PLARGE_INTEGER   ByteOffset,
        _In_opt_ PULONG           Key
);NTSTATUS NtReadFile(
        _In_     HANDLE           FileHandle,
        _In_opt_ HANDLE           Event,
        _In_opt_ PIO_APC_ROUTINE  ApcRoutine,
        _In_opt_ PVOID            ApcContext,
        _Out_    PIO_STATUS_BLOCK IoStatusBlock,
        _Out_    PVOID            Buffer,
        _In_     ULONG            Length,
        _In_opt_ PLARGE_INTEGER   ByteOffset,
        _In_opt_ PULONG           Key
);
NTSTATUS NtFlushBuffersFile(
        _In_  HANDLE           FileHandle,
        _Out_ PIO_STATUS_BLOCK IoStatusBlock
);
NTSTATUS NtWaitForSingleObject(
        _In_     HANDLE         Handle,
        _In_     BOOLEAN        Alertable,
        _In_opt_ PLARGE_INTEGER Timeout
);
NTSTATUS NtQueryDirectoryFile(
        _In_     HANDLE                 FileHandle,
        _In_opt_ HANDLE                 Event,
        _In_opt_ PIO_APC_ROUTINE        ApcRoutine,
        _In_opt_ PVOID                  ApcContext,
        _Out_    PIO_STATUS_BLOCK       IoStatusBlock,
        _Out_    PVOID                  FileInformation,
        _In_     ULONG                  Length,
        _In_     FILE_INFORMATION_CLASS FileInformationClass,
        _In_     BOOLEAN                ReturnSingleEntry,
        _In_opt_ PUNICODE_STRING        FileName,
        _In_     BOOLEAN                RestartScan
);
NTSTATUS NtCreateEvent(
        _Out_    PHANDLE            EventHandle,
        _In_     ACCESS_MASK        DesiredAccess,
        _In_opt_ POBJECT_ATTRIBUTES ObjectAttributes,
        _In_     EVENT_TYPE         EventType,
        _In_     BOOLEAN            InitialState
);

#if 0  // TODO: Remove
typedef struct ALIGNEDBUFFER {
    void *buf;
    int npages;
} ALIGNED_BUFFER;

BOOL WINAPI WriteFileGather(
        _In_       HANDLE               hFile,
        _In_       ALIGNED_BUFFER       AlignedBuffers[],
        _In_       DWORD                nNumberOfBytesToWrite,
        _Reserved_ LPDWORD              lpReserved,
        _Inout_    LPOVERLAPPED         lpOverlapped
);
BOOL WINAPI ReadFileScatter(
        _In_       HANDLE               hFile,
        _In_       ALIGNED_BUFFER       AlignedBuffers[],
        _In_       DWORD                nNumberOfBytesToRead,
        _Reserved_ LPDWORD              lpReserved,
        _Inout_    LPOVERLAPPED         lpOverlapped
);
#endif


BOOL WINAPI WriteFile(
        _In_       HANDLE               hFile,
        _In_       LPVOID               lpBuffer,
        _In_       DWORD                nNumberOfBytesToWrite,
        _Out_opt_  LPDWORD              lpNumberBytesWriten,
        _Inout_    LPOVERLAPPED         lpOverlapped
);
BOOL WINAPI ReadFile(
        _In_       HANDLE               hFile,
        _In_       LPVOID               lpBuffer,
        _In_       DWORD                nNumberOfBytesToRead,
        _Out_opt_  LPDWORD              lpNumberBytesRead,
        _Inout_    LPOVERLAPPED         lpOverlapped
);


VOID
KtlInitUnicodeString (
        __out PUNICODE_STRING DestinationString,
        __in_opt PCWSTR SourceString
);
