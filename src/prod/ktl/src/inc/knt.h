/*++

Copyright (c) 2010  Microsoft Corporation

Module Name:

    knt.h

Abstract:

    This file defines the KNt wrappers for the NT API.

Author:

    Norbert P. Kusters (norbertk) 17-Nov-2010

Environment:

    User mode

Notes:

--*/

class KNt {

    public:

        static
        NTSTATUS
        CreateFile(
            __out HANDLE* FileHandle,
            __in ACCESS_MASK DesiredAccess,
            __in OBJECT_ATTRIBUTES* ObjectAttributes,
            __out IO_STATUS_BLOCK* IoStatusBlock,
            __in_opt LARGE_INTEGER* AllocationSize,
            __in ULONG FileAttributes,
            __in ULONG ShareAccess,
            __in ULONG CreateDisposition,
            __in ULONG CreateOptions,
            __in_bcount_opt(EaLength) VOID* EaBuffer,
            __in ULONG EaLength
            );

        static
        NTSTATUS
        OpenFile(
            __out HANDLE* FileHandle,
            __in ACCESS_MASK DesiredAccess,
            __in OBJECT_ATTRIBUTES* ObjectAttributes,
            __out IO_STATUS_BLOCK* IoStatusBlock,
            __in ULONG ShareAccess,
            __in ULONG OpenOptions
            );

        static
        NTSTATUS
        DeleteFile(
            __in_z PCWCHAR FileName
            );

        static
        NTSTATUS
        Close(
            __in HANDLE Handle
            );

        static
        NTSTATUS
        QueryInformationFile(
            __in HANDLE FileHandle,
            __out IO_STATUS_BLOCK* IoStatusBlock,
            __out_bcount(Length) VOID* FileInformation,
            __in ULONG Length,
            __in FILE_INFORMATION_CLASS FileInformationClass
            );

        static
        NTSTATUS
        SetInformationFile(
            __in HANDLE FileHandle,
            __out IO_STATUS_BLOCK* IoStatusBlock,
            __in_bcount(Length) VOID* FileInformation,
            __in ULONG Length,
            __in FILE_INFORMATION_CLASS FileInformationClass
            );

        static
        NTSTATUS
        FsControlFile(
            __in HANDLE FileHandle,
            __in_opt HANDLE Event,
            __in_opt PIO_APC_ROUTINE ApcRoutine,
            __in_opt VOID* ApcContext,
            __out IO_STATUS_BLOCK* IoStatusBlock,
            __in ULONG FsControlCode,
            __in_bcount_opt(InputBufferLength) VOID* InputBuffer,
            __in ULONG InputBufferLength,
            __out_bcount_opt(OutputBufferLength) VOID* OutputBuffer,
            __in ULONG OutputBufferLength
            );

        static
        NTSTATUS
        WriteFile(
            __in HANDLE FileHandle,
            __in_opt HANDLE Event,
            __in_opt PIO_APC_ROUTINE ApcRoutine,
            __in_opt VOID* ApcContext,
            __out IO_STATUS_BLOCK* IoStatusBlock,
            __in_bcount(Length) VOID* Buffer,
            __in ULONG Length,
            __in_opt LARGE_INTEGER* ByteOffset,
            __in_opt ULONG* Key
            );

        static
        NTSTATUS
        ReadFile(
            __in HANDLE FileHandle,
            __in_opt HANDLE Event,
            __in_opt PIO_APC_ROUTINE ApcRoutine,
            __in_opt VOID* ApcContext,
            __out IO_STATUS_BLOCK* IoStatusBlock,
            __in_bcount(Length) VOID* Buffer,
            __in ULONG Length,
            __in_opt LARGE_INTEGER* ByteOffset,
            __in_opt ULONG* Key
            );

        static
        NTSTATUS
        FlushBuffersFile(
            __in HANDLE FileHandle,
            __out IO_STATUS_BLOCK* IoStatusBlock
            );

        static
        NTSTATUS
        WaitForSingleObject(
            __in HANDLE Handle,
            __in BOOLEAN Alertable,
            __in_opt LARGE_INTEGER* Timeout
            );

        static
        NTSTATUS
        CreateEvent(
            __out HANDLE* EventHandle,
            __in ACCESS_MASK DesiredAccess,
            __in_opt OBJECT_ATTRIBUTES* ObjectAttributes,
            __in EVENT_TYPE EventType,
            __in BOOLEAN InitialState
            );


        static
        ULONG GetPageSize();

        static
        ULONGLONG
        GetTickCount64(
            );


        static
        LONGLONG
        GetSystemTime(
            );

        static
        LONGLONG
        GetPerformanceTime(
            );

        static
        VOID
        Sleep(
            __in ULONG Milliseconds
            );

};
