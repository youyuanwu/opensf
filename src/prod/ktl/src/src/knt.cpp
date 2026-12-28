/*++

Module Name:

    KNt.cpp

Abstract:

    This file contains the user mode implementation of the KNt routines.

Author:

    Norbert P. Kusters (norbertk) 17-Nov-2010

Environment:

    User mode

Notes:

Revision History:

--*/

#include "KtlTime.h"
#include <thread>
#include <ktl.h>

NTSTATUS
KNt::CreateFile(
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
    )
{
    return NtCreateFile(
            FileHandle, DesiredAccess, ObjectAttributes, IoStatusBlock, AllocationSize, FileAttributes, ShareAccess,
            CreateDisposition, CreateOptions, EaBuffer, EaLength);
}

NTSTATUS
KNt::OpenFile(
    __out HANDLE* FileHandle,
    __in ACCESS_MASK DesiredAccess,
    __in OBJECT_ATTRIBUTES* ObjectAttributes,
    __out IO_STATUS_BLOCK* IoStatusBlock,
    __in ULONG ShareAccess,
    __in ULONG OpenOptions
    )
{
    return NtOpenFile(
            FileHandle, DesiredAccess, ObjectAttributes, IoStatusBlock, ShareAccess, OpenOptions);
}

NTSTATUS
KNt::DeleteFile(
    __in_z PCWCHAR FileName
    )
{
    NTSTATUS LocalStatus;
    OBJECT_ATTRIBUTES ObjectAttributes;
    UNICODE_STRING String;

    RtlInitUnicodeString(&String, FileName);

    InitializeObjectAttributes(
        &ObjectAttributes,
        &String,
        OBJ_CASE_INSENSITIVE,
        NULL,
        NULL
        );

    LocalStatus = NtDeleteFile( &ObjectAttributes );

    return(LocalStatus);
}

NTSTATUS
KNt::Close(
    __in HANDLE Handle
    )
{
    return NtClose(
            Handle);
}


NTSTATUS
KNt::QueryInformationFile(
    __in HANDLE FileHandle,
    __out IO_STATUS_BLOCK* IoStatusBlock,
    __out_bcount(Length) VOID* FileInformation,
    __in ULONG Length,
    __in FILE_INFORMATION_CLASS FileInformationClass
    )
{
    return NtQueryInformationFile(
            FileHandle, IoStatusBlock, FileInformation, Length, FileInformationClass);
}

NTSTATUS
KNt::SetInformationFile(
    __in HANDLE FileHandle,
    __out IO_STATUS_BLOCK* IoStatusBlock,
    __in_bcount(Length) VOID* FileInformation,
    __in ULONG Length,
    __in FILE_INFORMATION_CLASS FileInformationClass
    )
{
    return NtSetInformationFile(
            FileHandle, IoStatusBlock, FileInformation, Length, FileInformationClass);
}

NTSTATUS
KNt::FsControlFile(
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
    )
{
    return NtFsControlFile(
            FileHandle, Event, ApcRoutine, ApcContext, IoStatusBlock, FsControlCode, InputBuffer, InputBufferLength,
            OutputBuffer, OutputBufferLength);
}

NTSTATUS
KNt::WriteFile(
    __in HANDLE FileHandle,
    __in_opt HANDLE Event,
    __in_opt PIO_APC_ROUTINE ApcRoutine,
    __in_opt VOID* ApcContext,
    __out IO_STATUS_BLOCK* IoStatusBlock,
    __in_bcount(Length) VOID* Buffer,
    __in ULONG Length,
    __in_opt LARGE_INTEGER* ByteOffset,
    __in_opt ULONG* Key
    )
{
    return NtWriteFile(
            FileHandle, Event, ApcRoutine, ApcContext, IoStatusBlock, Buffer, Length, ByteOffset, Key);
}

NTSTATUS
KNt::ReadFile(
    __in HANDLE FileHandle,
    __in_opt HANDLE Event,
    __in_opt PIO_APC_ROUTINE ApcRoutine,
    __in_opt VOID* ApcContext,
    __out IO_STATUS_BLOCK* IoStatusBlock,
    __in_bcount(Length) VOID* Buffer,
    __in ULONG Length,
    __in_opt LARGE_INTEGER* ByteOffset,
    __in_opt ULONG* Key
    )
{
    return NtReadFile(
            FileHandle, Event, ApcRoutine, ApcContext, IoStatusBlock, Buffer, Length, ByteOffset, Key);
}

NTSTATUS
KNt::FlushBuffersFile(
    __in HANDLE FileHandle,
    __out IO_STATUS_BLOCK* IoStatusBlock
    )
{
    return NtFlushBuffersFile(
            FileHandle, IoStatusBlock);
}

NTSTATUS
KNt::WaitForSingleObject(
    __in HANDLE Handle,
    __in BOOLEAN Alertable,
    __in_opt LARGE_INTEGER* Timeout
    )
{
    return NtWaitForSingleObject(
            Handle, Alertable, Timeout);
}

NTSTATUS
KNt::CreateEvent(
    __out HANDLE* EventHandle,
    __in ACCESS_MASK DesiredAccess,
    __in_opt OBJECT_ATTRIBUTES* ObjectAttributes,
    __in EVENT_TYPE EventType,
    __in BOOLEAN InitialState
    )
{
    return NtCreateEvent(
            EventHandle, DesiredAccess, ObjectAttributes, EventType, InitialState);
}

ULONG KNt::GetPageSize()
{
    static const auto pageSize = []
    {
        auto size = sysconf(_SC_PAGESIZE);
        KInvariant(size > 0);
        return static_cast<ULONG>(size);
    }();
    return pageSize;
}

ULONGLONG
KNt::GetTickCount64(
    )

/*++

Routine Description:

    This routine returns number of milliseconds that have elapsed since the system was started.

Arguments:

    None.

Return Value:

    The number of milliseconds that have elapsed since the system was started.

--*/

{
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}


LONGLONG
KNt::GetSystemTime(
    )

/*++

Routine Description:

    This routine returns the number of 100-nanosecond intervals since January 1, 1601 (UTC).

Arguments:

    None.

Return Value:

    The number of 100-nanosecond intervals since January 1, 1601 (UTC).

--*/

{
    auto now = std::chrono::floor<ktl::time::ticks>(std::chrono::system_clock::now());
    return (now - ktl::time::epoch).count();
}

LONGLONG
KNt::GetPerformanceTime(
    )

/*++

Routine Description:

    This routine returns a monotonic timestamp in 100 ns ticks.

Arguments:

    None.

Return Value:

    Performance counter

--*/

{
    using namespace std::chrono;
    return duration_cast<ktl::time::ticks>(steady_clock::now().time_since_epoch()).count();
}


VOID
KNt::Sleep(
    __in ULONG Milliseconds
    )
/*++
 *
 * Routine Description:
 *      This routine causes the thread to sleep for the specified number of
 *      milliseconds. Windows waits are alertable and may return early.
 *
 * Arguments:
 *      Milliseconds - Specifies the number of milliseconds to wait.
 *
 * Return Value:
 *      None
 *
 * Note:
 *      This routine should not be called by threads that are part of the RVD thread
 *      pool.
 *
-*/

{

    if (Milliseconds == 0) { std::this_thread::yield(); }
    else { std::this_thread::sleep_for(std::chrono::milliseconds(Milliseconds)); }

}
