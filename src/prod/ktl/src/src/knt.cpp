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

#if !defined(PLATFORM_UNIX)
NTSTATUS
KNt::CreateSection(
    __out    HANDLE&                    SectionHandle,
    __in     ACCESS_MASK                DesiredAccess,
    __in_opt OBJECT_ATTRIBUTES* const   ObjectAttributes,
    __in_opt LARGE_INTEGER* const       MaximumSize,
    __in     ULONG                      SectionPageProtection,
    __in     ULONG                      AllocationAttributes,
    __in_opt HANDLE const               FileHandle
    )
{
    return NtCreateSection(&SectionHandle, DesiredAccess, ObjectAttributes, MaximumSize, SectionPageProtection, AllocationAttributes, FileHandle);
}

NTSTATUS
KNt::MapViewOfSection(
    __in        HANDLE                  SectionHandle,
    __inout     VOID*&                  BaseAddress,
    __in        ULONG_PTR               ZeroBits,
    __in        SIZE_T                  CommitSize,
    __inout_opt LARGE_INTEGER* const    SectionOffset,
    __inout     SIZE_T&                 ViewSize,
    __in        SECTION_INHERIT         InheritDisposition,
    __in        ULONG                   AllocationType,
    __in        ULONG                   Win32Protect
    )
{
    HANDLE currentProcessHandle = NtCurrentProcess();
    return NtMapViewOfSection(SectionHandle, currentProcessHandle, &BaseAddress, ZeroBits, CommitSize, SectionOffset, &ViewSize, InheritDisposition, AllocationType, Win32Protect);

}

NTSTATUS
KNt::UnmapViewOfSection(
    __in_opt VOID* const    BaseAddress
    )
{
    HANDLE currentProcessHandle = NtCurrentProcess();
    return NtUnmapViewOfSection(currentProcessHandle, BaseAddress);
}

NTSTATUS
KNt::FlushVirtualMemory(
    __inout VOID*&              BaseAddress,
    __inout SIZE_T&             RegionSize,
    __out   IO_STATUS_BLOCK&    IoStatus
    )
{
    HANDLE currentProcessHandle = NtCurrentProcess();
    return  NtFlushVirtualMemory(currentProcessHandle, &BaseAddress, &RegionSize, &IoStatus);
}
#endif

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
KNt::QueryFullAttributesFile(
    __in OBJECT_ATTRIBUTES& ObjectAttributes,
    __out FILE_NETWORK_OPEN_INFORMATION& Result)
{
    return NtQueryFullAttributesFile(&ObjectAttributes, &Result);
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
KNt::DeviceIoControlFile(
    __in HANDLE FileHandle,
    __in_opt HANDLE Event,
    __in_opt PIO_APC_ROUTINE ApcRoutine,
    __in_opt VOID* ApcContext,
    __out IO_STATUS_BLOCK* IoStatusBlock,
    __in ULONG IoControlCode,
    __in_bcount_opt(InputBufferLength) VOID* InputBuffer,
    __in ULONG InputBufferLength,
    __out_bcount_opt(OutputBufferLength) VOID* OutputBuffer,
    __in ULONG OutputBufferLength
    )
{
    return NtDeviceIoControlFile(
            FileHandle, Event, ApcRoutine, ApcContext, IoStatusBlock, IoControlCode, InputBuffer, InputBufferLength,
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
KNt::QueryDirectoryFile(
    __in HANDLE FileHandle,
    __in_opt HANDLE Event,
    __in_opt PIO_APC_ROUTINE ApcRoutine,
    __in_opt VOID* ApcContext,
    __out IO_STATUS_BLOCK* IoStatusBlock,
    __out_bcount(Length) VOID* FileInformation,
    __in ULONG Length,
    __in FILE_INFORMATION_CLASS FileInformationClass,
    __in BOOLEAN ReturnSingleEntry,
    __in_opt UNICODE_STRING* FileName,
    __in BOOLEAN RestartScan
    )
{
    return NtQueryDirectoryFile(
            FileHandle, Event, ApcRoutine, ApcContext, IoStatusBlock, FileInformation, Length, FileInformationClass,
            ReturnSingleEntry, FileName, RestartScan);
}


NTSTATUS
KNt::QuerySystemInformation(
    __in SYSTEM_INFORMATION_CLASS SystemInformationClass,
    __out_bcount_part_opt(SystemInformationLength, *ReturnLength) VOID* SystemInformation,
    __in ULONG SystemInformationLength,
    __out_opt ULONG* ReturnLength
    )
{
    return NtQuerySystemInformation(
            SystemInformationClass, SystemInformation, SystemInformationLength, ReturnLength);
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

NTSTATUS
KNt::QueryVolumeInformationFile(
    __in HANDLE FileHandle,
    __out PIO_STATUS_BLOCK IoStatusBlock,
    __out_bcount(Length) PVOID FsInformation,
    __in ULONG Length,
    __in FS_INFORMATION_CLASS FsInformationClass
    )
{
    return NtQueryVolumeInformationFile(
            FileHandle, IoStatusBlock, FsInformation, Length, FsInformationClass);
}

//** Object Manager API
NTSTATUS
KNt::OpenDirectoryObject(
    __out HANDLE& DirectoryHandle,
    __in ACCESS_MASK DesiredAccess,
    __in OBJECT_ATTRIBUTES& ObjectAttributes)
{
    return NtOpenDirectoryObject(&DirectoryHandle, DesiredAccess, &ObjectAttributes);
}

NTSTATUS
KNt::OpenSymbolicLinkObject(
    __out HANDLE& LinkHandle,
    __in ACCESS_MASK DesiredAccess,
    __in OBJECT_ATTRIBUTES& ObjectAttributes)
{
    return NtOpenSymbolicLinkObject(&LinkHandle, DesiredAccess, &ObjectAttributes);
}

NTSTATUS
KNt::QuerySymbolicLinkObject(
    __in HANDLE LinkHandle,
    __inout UNICODE_STRING& LinkTarget,
    __out_opt ULONG* ReturnedLength)
{
    return NtQuerySymbolicLinkObject(LinkHandle, &LinkTarget, ReturnedLength);
}

NTSTATUS
KNt::QueryDirectoryObject(
    __in HANDLE DirectoryHandle,
    _Out_writes_bytes_opt_(Length) VOID* Buffer,
    __in ULONG Length,
    __in BOOLEAN ReturnSingleEntry,
    _In_ BOOLEAN RestartScan,
    __inout ULONG& Context,
    __out_opt ULONG* ReturnLength)
{
    return NtQueryDirectoryObject(DirectoryHandle, Buffer, Length, ReturnSingleEntry, RestartScan, &Context, ReturnLength);
}


ULONG KNt::GetPageSize()
{
    static const auto pageSize = []
    {
#if defined(PLATFORM_UNIX)
        auto size = sysconf(_SC_PAGESIZE);
        KInvariant(size > 0);
        return static_cast<ULONG>(size);
#else
        SYSTEM_INFO info{};
        GetSystemInfo(&info);
        return info.dwPageSize;
#endif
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

#if !defined(PLATFORM_UNIX)
BOOLEAN
KNt::IsWithinStack(
    __in PVOID Address
    )
/*++
 *
 * Routine Description:
 *      This return tests to see if the addres is on the current thread stack.
 *
 * Arguments:
 *      Address - Address to test, it may be zero.
 *
 * Return Value:
 *      Returns true of the address is on the current thread stack.
 *
 * Note:
 *
-*/
{
    ULONG_PTR StackBase = (ULONG_PTR)(((PNT_TIB)NtCurrentTeb())->StackBase);
    ULONG_PTR StackLimit = (ULONG_PTR)(((PNT_TIB)NtCurrentTeb())->StackLimit);

    if (((ULONG_PTR)Address >= StackLimit) && ((ULONG_PTR) Address < StackBase))
    {
        return(TRUE);
    }

    return(FALSE);
}

#endif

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

#if defined(PLATFORM_UNIX)
    if (Milliseconds == 0) { std::this_thread::yield(); }
    else { std::this_thread::sleep_for(std::chrono::milliseconds(Milliseconds)); }
#else
    SleepEx(Milliseconds, TRUE);
#endif

}

#if !defined(PLATFORM_UNIX)

NTSTATUS
KNt::UrlCanonicalize(
    __in PCWSTR pszUrl,
    __out_ecount_part(*pcchCanonicalized, *pcchCanonicalized) PWSTR pszCanonicalized,
    __inout ULONG *pcchCanonicalized,
    __in ULONG dwFlags)
{
    HRESULT hr = ::UrlCanonicalizeW(pszUrl, pszCanonicalized, pcchCanonicalized, dwFlags);
    if (FAILED(hr))
    {
        return STATUS_INVALID_ADDRESS;
    }
    else
    {
        return STATUS_SUCCESS;
    }
}

NTSTATUS
KNt::UrlEscape(
    __in PCWSTR pszUrl,
    __out_ecount_part(*pcchEscaped, *pcchEscaped) PWSTR pszEscaped,
    __inout ULONG *pcchEscaped,
    __in ULONG dwFlags)
{
    HRESULT hr = ::UrlEscapeW(pszUrl, pszEscaped, pcchEscaped, dwFlags);
    if (FAILED(hr))
    {
        // If the pcchEscaped buffer was too small to contain the result, UrlEscapeW returns E_POINTER and the value pointed to by pcchEscaped is set to the required buffer size. 
        if (hr == E_POINTER)
        {
            return STATUS_BUFFER_TOO_SMALL;
        }
        else
        {
            return STATUS_INVALID_ADDRESS;
        }
    }
    else
    {
        return STATUS_SUCCESS;
    }
}

#endif

