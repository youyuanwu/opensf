/*
   (c) 2010 by Microsoft Corp.  All Rights Reserved.

   ktrace.h

   Description:

     Kernel Template Library (KTL)
     Template classes & definitions for manifest-based ETW Tracing.

History:
     raymcc        10-Oct-2010        Initial version

--*/


#pragma once

#include <stdarg.h>
#include <cinttypes>
#include <cstdio>
#include <format>
#include <cstdint>
#include <KTraceEvents.h>

import opensf.ktl.status;

extern volatile bool KDbgMirrorToDebugger;


//
// This section describes a hook where KTL traces can be routed back up
// to another component. 
//
// Since KTL is architecturally under other components there is a special
// callback mechanism used so that KTL can call "up" to trace consumer.
// The trace consumer code would register the callback with KTL using the
// RegisterKtlTraceCallback() api. The registration is
// per process and independent of any KTL system.
//

//
// Function prototype for the trace callback into the trace provider
//
typedef void (*KtlTraceCallback)(
    /* [in] */ const wchar_t* TypeText,
    /* [in] */ std::uint16_t Level,
    /* [in] */ const char* Text
   );

extern void RegisterKtlTraceCallback(
    /* [in] */ KtlTraceCallback Callback
);  

extern KtlTraceCallback g_KtlTraceCallback;


inline bool IsKtlTraceCallbackEnabled()
{
    return(g_KtlTraceCallback != nullptr);
}

inline void InvokeKtlTraceCallback(
    /* [in] */ const wchar_t* TypeText,
    /* [in] */ std::uint16_t Level,
    /* [in] */ const char* Text
    )
{
    (*g_KtlTraceCallback)(TypeText, Level, Text);
}


// Types
#define typeCALLED L"CALLED"
#define typeWDATA L"WDATA"
#define typeWSTATUS L"WSTATUS"
#define typePRINTF L".PRINTF"
#define typeCHECKPOINT L".CHECKPOINT"
#define typeINFORMATIONAL L"INFORMATIONAL"
#define typeREQUEST L"REQUEST"
#define typeERROR L"ERROR"
#define typeCONFIG L"CONFIG"

// Levels - Copied from f:\gitroot\WindowsFabric\src\prod\src\Common\LogLevel.h
#define levelSilent   0
#define levelCritical 1
#define levelError    2
#define levelWarning  3
#define levelInfo     4
#define levelNoise    5
#define levelAll      99

class __KDbgFuncTracker
{
    ktl::StatusCode    _ExitCode;
    const char *_FuncName;
    const char *_Message;
public:
     __KDbgFuncTracker(const char* FuncName, int Line, const char* File)
     {
         TRACE_EID_DBG_FUNCTION_ENTRY(FuncName, Line, File);

         _FuncName = FuncName;
         _Message = "";
     }

     void SetStatus(ktl::StatusCode Code, const char* Message)
     {
          _ExitCode = Code;
          _Message = Message;
     }

     ~__KDbgFuncTracker()
     {
         TRACE_EID_DBG_FUNCTION_EXIT(_FuncName, _ExitCode, _Message);
     }
};


namespace ktl::detail
{
    inline bool mirror_to_console() noexcept
    {
#if DEBUGOUT_TO_CONSOLE
        return KDbgMirrorToDebugger;
#else
        return false;
#endif
    }

    template<size_t N, class... Args>
    void format_trace(char (&buffer)[N], std::format_string<Args...> format, Args&&... args)
    {
        auto result = std::format_to_n(buffer, N - 1, format, std::forward<Args>(args)...);
        *result.out = '\0';
    }

    template<size_t N>
    ktl::StatusCode vformat_trace(char (&buffer)[N], char const* format, va_list args)
    {
        auto length = std::vsnprintf(buffer, N, format, args);
        if (length < 0) { buffer[0] = '\0'; }
        // Trace callers expect HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER), not STATUS_BUFFER_TOO_SMALL.
        constexpr auto truncated = static_cast<ktl::StatusCode>(0x8007007au);
        return length < 0 || static_cast<size_t>(length) >= N ? truncated : ktl::status::success;
    }
}

inline ktl::StatusCode __KDbgPrintf(const char *Fmt, ...)
{
    char Dest[512];
    va_list args;
    va_start(args, Fmt);

    ktl::StatusCode Res = ktl::detail::vformat_trace(Dest, Fmt, args);
    va_end(args);
    TRACE_EID_DBG_PRINTF(Dest);

    if (IsKtlTraceCallbackEnabled())
    {
        InvokeKtlTraceCallback(typePRINTF, levelNoise, Dest);
    }

    if (ktl::detail::mirror_to_console())
    {
        std::printf("%s\n", Dest);
    }

    return Res;
}

inline ktl::StatusCode __KDbgPrintfVarArgs(const char *Fmt, va_list Args)
{
    char Dest[512];

    ktl::StatusCode Res = ktl::detail::vformat_trace(Dest, Fmt, Args);
    TRACE_EID_DBG_PRINTF(Dest);
    
    if (IsKtlTraceCallbackEnabled())
    {
        InvokeKtlTraceCallback(typePRINTF, levelNoise, Dest);
    }

    if (ktl::detail::mirror_to_console())
    {
        std::printf("%s\n", Dest);
    }

    return Res;
}

inline ktl::StatusCode __KDbgPrintfInformational(const char *Fmt, ...)
{
    char Dest[512];
    va_list args;
    va_start(args, Fmt);

    ktl::StatusCode Res = ktl::detail::vformat_trace(Dest, Fmt, args);
    va_end(args);
    TRACE_EID_DBG_PRINTF_INFORMATIONAL(Dest);
    
    if (IsKtlTraceCallbackEnabled())
    {
        InvokeKtlTraceCallback(typeINFORMATIONAL, levelInfo, Dest);
    }

    if (ktl::detail::mirror_to_console())
    {
        std::printf("%s\n", Dest);
    }

    return Res;
}


inline void __KDbgCheckpoint(std::uint32_t Id, const char* Message, const char* Func, int Line, const char* File)
{
    TRACE_EID_DBG_CHECKPOINT(Id, Message, Func, Line, File);

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "Checkpoint Id: {} Message: {}\n  Function: {} Line: {}\n  File: {}\n",
                static_cast<int>(Id), Message ? Message : "(null)", Func, Line, File);
        InvokeKtlTraceCallback(typeCHECKPOINT, levelNoise, Dest);
    }
    if (ktl::detail::mirror_to_console())
    {
        std::printf("Checkpoint Id: %d Message: %s\n\tFunction: %s Line: %d\n\tFile: %s\n",
                    Id,
                    Message,
                    Func,
                    Line,
                    File);
    }
}

inline void __KDbgCheckpoint(KActivityId Id, const char* Message, const char* Func, int Line, const char* File)
{
    TRACE_EID_DBG_CHECKPOINT_AI(Id.Get(), Message, Func, Line, File);

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "Checkpoint ActivityId: {:x} Message: {}\n  Function: {} Line: {}\n  File: {}\n",
                Id.Get(), Message ? Message : "(null)", Func, Line, File);
        InvokeKtlTraceCallback(typeCHECKPOINT, levelNoise, Dest);
    }
    
    if (ktl::detail::mirror_to_console())
    {
        std::printf("Checkpoint ActivityId: %" PRIx64 " Message: %s\n\tFunction: %s Line: %d\n\tFile: %s\n",
                    Id.Get(),
                    Message,
                    Func,
                    Line,
                    File);
    }
}

inline void __KDbgCheckpointInformational(KActivityId Id, const char* Message, const char* Func, int Line, const char* File)
{
    TRACE_EID_DBG_CHECKPOINT_INFORMATIONAL(Id.Get(), Message, Func, Line, File);

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "Checkpoint ActivityId: {:x} Message: {}\n  Function: {} Line: {}\n  File: {}\n",
                Id.Get(), Message ? Message : "(null)", Func, Line, File);
        InvokeKtlTraceCallback(typeINFORMATIONAL, levelInfo, Dest);
    }
    if (ktl::detail::mirror_to_console())
    {
        std::printf("Checkpoint ActivityId: %" PRIx64 " Message: %s\n\tFunction: %s Line: %d\n\tFile: %s\n",
                    Id.Get(),
                    Message,
                    Func,
                    Line,
                    File
                        );
    }
}

inline void __KDbgCheckpointWData(
                    std::uint32_t Id,
                    const char* Message,
                    ktl::StatusCode Status,
                    std::uint64_t D1,
                    std::uint64_t D2,
                    std::uint64_t D3,
                    std::uint64_t D4,
                    const char* Func,
                    int Line,
                    const char* File)
{
    TRACE_EID_DBG_CHECKPOINT_WDATA(Id, Message, Status, D1, D2, D3, D4, Func, Line, File);

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "Checkpoint Id: {} Message: {} Status: {:8X}\n  D1: {:16X}  D2: {:16X}  D3: {:16X}  D4: {:16X}\n  Function: {} Line: {}\n  File: {}\n",
                static_cast<int>(Id), Message ? Message : "(null)", static_cast<std::uint32_t>(Status), D1, D2, D3, D4, Func, Line, File);
        InvokeKtlTraceCallback(typeWDATA, levelNoise, Dest);
    }
    if (ktl::detail::mirror_to_console())
    {
        std::printf("Checkpoint Id: %d Message: %s Status: %8.1X\n"
                    "\tD1: %16.1" PRIX64 "  D2: %16.1" PRIX64 "  D3: %16.1" PRIX64 "  D4: %16.1" PRIX64
                    "\n\tFunction: %s Line: %d\n\tFile: %s\n",

                    Id,
                    Message,
                    Status,
                    D1,
                    D2,
                    D3,
                    D4,
                    Func,
                    Line,
                    File);
    }
}

inline void __KDbgCheckpointWData(
                    KActivityId Id,
                    const char* Message,
                    ktl::StatusCode Status,
                    std::uint64_t D1,
                    std::uint64_t D2,
                    std::uint64_t D3,
                    std::uint64_t D4,
                    const char* Func,
                    int Line,
                    const char* File)
{
    TRACE_EID_DBG_CHECKPOINT_WDATA_AI(Id.Get(), Message, Status, D1, D2, D3, D4, Func, Line, File);

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "Checkpoint Activity Id: {:x} Message: {} Status: {:8X}\n  D1: {:16X}  D2: {:16X}  D3: {:16X}  D4: {:16X}\n  Function: {} Line: {}\n  File: {}\n",
                Id.Get(), Message ? Message : "(null)", static_cast<std::uint32_t>(Status), D1, D2, D3, D4, Func, Line, File);
        InvokeKtlTraceCallback(typeWDATA, levelNoise, Dest);
    }
    if (ktl::detail::mirror_to_console())
    {
        std::printf("Checkpoint Activity Id: %" PRIx64 " Message: %s Status: %8.1X\n"
                    "\tD1: %16.1" PRIX64 "  D2: %16.1" PRIX64 "  D3: %16.1" PRIX64 "  D4: %16.1" PRIX64
                    "\n\tFunction: %s Line: %d\n\tFile: %s\n",

                    Id.Get(),
                    Message,
                    Status,
                    D1,
                    D2,
                    D3,
                    D4,
                    Func,
                    Line,
                    File);
    }
}

inline void __KDbgCheckpointWDataInformational(
                    KActivityId Id,
                    const char* Message,
                    ktl::StatusCode Status,
                    std::uint64_t D1,
                    std::uint64_t D2,
                    std::uint64_t D3,
                    std::uint64_t D4,
                    const char* Func,
                    int Line,
                    const char* File)
{
    TRACE_EID_DBG_CHECKPOINT_WDATA_INFORMATIONAL(Id.Get(), Message, Status, D1, D2, D3, D4, Func, Line, File);

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "Checkpoint Activity Id: {:x} Message: {} Status: {:8X}\n  D1: {:16X}  D2: {:16X}  D3: {:16X}  D4: {:16X}\n  Function: {} Line: {}\n  File: {}\n",
                Id.Get(), Message ? Message : "(null)", static_cast<std::uint32_t>(Status), D1, D2, D3, D4, Func, Line, File);
        InvokeKtlTraceCallback(typeINFORMATIONAL, levelInfo, Dest);
    }
    if (ktl::detail::mirror_to_console())
    {
        std::printf("Checkpoint Activity Id: %" PRIx64 " Message: %s Status: %8.1X\n"
                    "\tD1: %16.1" PRIX64 "  D2: %16.1" PRIX64 "  D3: %16.1" PRIX64 "  D4: %16.1" PRIX64
                    "\n\tFunction: %s Line: %d\n\tFile: %s\n",

                    Id.Get(),
                    Message,
                    Status,
                    D1,
                    D2,
                    D3,
                    D4,
                    Func,
                    Line,
                    File);
    }
}

inline void __KDbgCheckpointWStatus(
                    std::uint32_t Id,
                    const char* Message,
                    ktl::StatusCode Status,
                    const char* Func,
                    int Line,
                    const char* File)
{
    TRACE_EID_DBG_CHECKPOINT_WSTATUS(Id, Message, Status, Func, Line, File);

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "Checkpoint Id: {} Message: {} Status: {:8X}\n  Function: {} Line: {}\n  File: {}\n",
                static_cast<int>(Id), Message ? Message : "(null)", static_cast<std::uint32_t>(Status), Func, Line, File);
        InvokeKtlTraceCallback(typeWSTATUS, levelNoise, Dest);
    }
    if (ktl::detail::mirror_to_console())
    {
        std::printf("Checkpoint Id: %d Message: %s Status: %8.1X\n\tFunction: %s Line: %d\n\tFile: %s\n",

                    Id,
                    Message,
                    Status,
                    Func,
                    Line,
                    File);
    }
}

inline void __KDbgCheckpointWStatus(
                    KActivityId Id,
                    const char* Message,
                    ktl::StatusCode Status,
                    const char* Func,
                    int Line,
                    const char* File)
{
    TRACE_EID_DBG_CHECKPOINT_WSTATUS_AI(Id.Get(), Message, Status, Func, Line, File);

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "Checkpoint Activity Id: {:x} Message: {} Status: {:8X}\n  Function: {} Line: {}\n  File: {}\n",
                Id.Get(), Message ? Message : "(null)", static_cast<std::uint32_t>(Status), Func, Line, File);
        InvokeKtlTraceCallback(typeWSTATUS, levelNoise, Dest);
    }
    if (ktl::detail::mirror_to_console())
    {
        std::printf("Checkpoint Activity Id: %" PRIx64 " Message: %s Status: %8.1X\n\tFunction: %s Line: %d\n\tFile: %s\n",

                    Id.Get(),
                    Message,
                    Status,
                    Func,
                    Line,
                    File);
    }
}

inline void __KDbgCheckpointWStatusInformational(
                    KActivityId Id,
                    const char* Message,
                    ktl::StatusCode Status,
                    const char* Func,
                    int Line,
                    const char* File)
{
    TRACE_EID_DBG_CHECKPOINT_WSTATUS_INFORMATIONAL(Id.Get(), Message, Status, Func, Line, File);

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "Checkpoint Activity Id: {:x} Message: {} Status: {:8X}\n  Function: {} Line: {}\n  File: {}\n",
                Id.Get(), Message ? Message : "(null)", static_cast<std::uint32_t>(Status), Func, Line, File);
        InvokeKtlTraceCallback(typeINFORMATIONAL, levelInfo, Dest);
    }
    if (ktl::detail::mirror_to_console())
    {
        std::printf("Checkpoint Activity Id: %" PRIx64 " Message: %s Status: %8.1X\n\tFunction: %s Line: %d\n\tFile: %s\n",

                    Id.Get(),
                    Message,
                    Status,
                    Func,
                    Line,
                    File);
    }
}


inline void __KDbgErrorWData(
                    KActivityId Id,
                    const char* Message,
                    ktl::StatusCode Status,
                    std::uint64_t D1,
                    std::uint64_t D2,
                    std::uint64_t D3,
                    std::uint64_t D4,
                    const char* Func,
                    int Line,
                    const char* File)
{
    TRACE_EID_DBG_ERROR_WDATA(Id.Get(), Message, Status, D1, D2, D3, D4, Func, Line, File);

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "Error Activity Id: {:16X} Message: {} Status: {:8X}\n  D1: {:16X}  D2: {:16X}  D3: {:16X}  D4: {:16X}\n  Function: {} Line: {}\n  File: {}\n",
                Id.Get(), Message ? Message : "(null)", static_cast<std::uint32_t>(Status), D1, D2, D3, D4, Func, Line, File);
        InvokeKtlTraceCallback(typeERROR, levelError, Dest);
    }
    if (ktl::detail::mirror_to_console())
    {
        std::printf("Error Activity Id: %16.1" PRIX64 " Message: %s Status: %8.1X\n"
                    "\tD1: %16.1" PRIX64 "  D2: %16.1" PRIX64 "  D3: %16.1" PRIX64 "  D4: %16.1" PRIX64
                    "\n\tFunction: %s Line: %d\n\tFile: %s\n",

                    Id.Get(),
                    Message,
                    Status,
                    D1,
                    D2,
                    D3,
                    D4,
                    Func,
                    Line,
                    File);
    }
}

inline void __KDbgErrorWStatus(
                    KActivityId Id,
                    const char* Message,
                    ktl::StatusCode Status,
                    const char* Func,
                    int Line,
                    const char* File)
{
    TRACE_EID_DBG_ERROR_WSTATUS(Id.Get(), Message, Status, 0, 0, 0, 0, Func, Line, File);

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "Error Activity Id: {:16X} Message: {} Status: {:8X}\n  Function: {} Line: {}\n  File: {}\n",
                Id.Get(), Message ? Message : "(null)", static_cast<std::uint32_t>(Status), Func, Line, File);
        InvokeKtlTraceCallback(typeERROR, levelError, Dest);
    }
    if (ktl::detail::mirror_to_console())
    {
        std::printf("Error Activity Id: %16.1" PRIX64 " Message: %s Status: %8.1X\n\tFunction: %s Line: %d\n\tFile: %s\n",

                    Id.Get(),
                    Message,
                    Status,
                    Func,
                    Line,
                    File);
    }
}


#define KDbgPrintf(...)                             __KDbgPrintf(__VA_ARGS__)
#define KDbgPrintfVarArgs(Fmt, VaList)              __KDbgPrintfVarArgs(Fmt, VaList)
#define KDbgPrintfInformational(...)                __KDbgPrintfInformational(__VA_ARGS__)
#define KDbgCheckpoint(Id, Message)                 __KDbgCheckpoint(Id, Message, __FUNCTION__, __LINE__, __FILE__)
#define KDbgCheckpointInformational(Id, Message)    __KDbgCheckpointInformational(Id, Message, __FUNCTION__, __LINE__, __FILE__)
#define KDbgCheckpointWData(Id, Message, Status, D1, D2, D3, D4) \
          __KDbgCheckpointWData(Id, Message, Status, D1, D2, D3, D4, __FUNCTION__, __LINE__, __FILE__)
#define KDbgCheckpointWDataInformational(Id, Message, Status, D1, D2, D3, D4) \
          __KDbgCheckpointWDataInformational(Id, Message, Status, D1, D2, D3, D4, __FUNCTION__, __LINE__, __FILE__)
#define KDbgCheckpointWStatus(Id, Message, Status) \
          __KDbgCheckpointWStatus(Id, Message, Status, __FUNCTION__, __LINE__, __FILE__)
#define KDbgCheckpointWStatusInformational(Id, Message, Status) \
          __KDbgCheckpointWStatusInformational(Id, Message, Status, __FUNCTION__, __LINE__, __FILE__)

#define KDbgErrorWData(Id, Message, Status, D1, D2, D3, D4) \
          __KDbgErrorWData(Id, Message, Status, D1, D2, D3, D4, __FUNCTION__, __LINE__, __FILE__)
#define KDbgErrorWStatus(Id, Message, Status) \
          __KDbgErrorWStatus(Id, Message, Status, __FUNCTION__, __LINE__, __FILE__)

//
// These macros are designed to compile to nothing unless KTRACE_DEBUG is defined
//

#if DBG
__declspec(selectany) volatile bool KDbgMirrorToDebugger = true;
#else
__declspec(selectany) volatile bool KDbgMirrorToDebugger = false;
#endif

#if DBG
#define KTRACE_DEBUG
#endif
#ifdef KTRACE_DEBUG
#define KDbgEntry()                                 __KDbgFuncTracker __dbg_tracker(__FUNCTION__, __LINE__, __FILE__)
#define KDbgExit(StatusCode, Message)               __dbg_tracker.SetStatus(StatusCode, Message)
#else
#define KDbgEntry()
#define KDbgExit(StatusCode, Message)
#endif

//
// Error traces
//

inline void
__KTraceOutOfMemory(
    KActivityId ActivityId,
    ktl::StatusCode Status,
    void* ContextPointer,
    std::uint64_t D1,
    std::uint64_t D2,
    const char* Function,
    int Line,
    const char* File
)
{
    TRACE_EID_ERR_OUT_OF_MEMORY(ActivityId.Get(), Status, ContextPointer, D1, D2, Function, Line, File);

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "Out of memory. Activity Id: {:16X} Status: {:8X}\n  Context: {:16X} D1: {:16X} D2: {:16X}\n  Function: {} Line: {}\n  File: {}\n",
                ActivityId.Get(), static_cast<std::uint32_t>(Status), (std::uint64_t)ContextPointer, D1, D2, Function, Line, File);
        InvokeKtlTraceCallback(typeERROR, levelError, Dest);
    }

    if (ktl::detail::mirror_to_console())
    {
        std::printf("Out of memory. Activity Id: %16.1" PRIX64 " Status: %8.1X\n"
                    "\tContext: %16.1" PRIX64 " D1: %16.1" PRIX64 " D2: %16.1" PRIX64
                    "\n\tFunction: %s Line: %d\n\tFile: %s\n",
                    ActivityId.Get(),
                    Status,
                    (std::uint64_t)ContextPointer,
                    D1,
                    D2,
                    Function,
                    Line,
                    File );
    }
}

/*++
 *
 * Routine Description:
 *      This macros is used to report when a memory allocation failure occured.
 *      Normally this macro not used when there is a KAsyncContext or
 *      KAsyncParentContext
 *
 * Arguments:
 *      ActivityId - Supplies the activity id for the current activity if there is
 *          one.
 *
 *      Status - Supplies that status that will be returned to the caller typically
 *          STATUS_INSUFFICIENT_RESOURCES.
 *
 *      Context - Supplies a context pointer which is typically the this pointer for
 *          the member function doing the allocated but maybe anything pointer that
 *          helps the correlate the error with other events.
 *
 *      D1 - Supplies additional ULONGLONG of information
 *
 *      D2 - Supplies additional ULONGLONG of information
 *
-*/

#define KTraceOutOfMemory(ActivityId, Status, Context, D1, D2) \
    __KTraceOutOfMemory(ActivityId, Status, Context, D1, D2, __FUNCTION__, __LINE__, __FILE__)

inline void
__KTraceFailedAsyncRequest(
    ktl::StatusCode Status,
    KAsyncContextBase *AsyncContext,
    std::uint64_t D1,
    std::uint64_t D2,
    const char* Function,
    int Line,
    const char* File
)
{
    std::uint64_t ActivityId = AsyncContext == nullptr ? 0 : AsyncContext->GetActivityId().Get();

    TRACE_EID_FAILED_ASYNC_REQUEST(ActivityId, Status, AsyncContext, D1, D2, Function, Line, File);

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "An Async request was failed. Activity Id: {:16X} Status: {:8X}\n  AsyncContext: {:16X} D1: {:16X} D2: {:16X}\n  Function: {} Line: {}\n  File: {}\n",
                ActivityId, static_cast<std::uint32_t>(Status), (std::uint64_t)AsyncContext, D1, D2, Function, Line, File);
        InvokeKtlTraceCallback(typeREQUEST, levelWarning, Dest);
    }
    if (ktl::detail::mirror_to_console())
    {
        std::printf("An Async request was failed. Activity Id: %16.1" PRIX64 " Status: %8.1X\n"
                    "\tAsyncContext: %16.1" PRIX64 " D1: %16.1" PRIX64 " D2: %16.1" PRIX64
                    "\n\tFunction: %s Line: %d\n\tFile: %s\n",
                    ActivityId,
                    Status,
                    (std::uint64_t)AsyncContext,
                    D1,
                    D2,
                    Function,
                    Line,
                    File );
    }
}

/*++
 *
 * Routine Description:
 *      This macros is used to report when a error is returned for Async operaiton
 *      including memory allocation failures.
 *
 * Arguments:
 *      Status - Supplies that status of that will be set on the async operation.
 *
 *      AsyncContext - Supplies either the AsyncContext or the Parent context for the
 *          ill fated operaiton. The activity id is extracted from the AsyncContext
 *          and the AsyncContext value is also logged.
 *
 *      D1 - Supplies additional ULONGLONG of information
 *
 *      D2 - Supplies additional ULONGLONG of information
 *
-*/

#define KTraceFailedAsyncRequest(Status, AsyncContext, D1, D2) \
    __KTraceFailedAsyncRequest(Status, AsyncContext, D1, D2, __FUNCTION__, __LINE__, __FILE__)

inline void
__KTraceCancelCalled(
    KAsyncContextBase *AsyncContext,
    bool Cancelable,
    bool Completed,
    std::uint64_t D1,
    const char* Function,
    int Line,
    const char* File
)
{
    std::uint64_t ActivityId = AsyncContext == nullptr ? 0 : AsyncContext->GetActivityId().Get();
    TRACE_EID_TRACE_CANCEL_CALLED(ActivityId, AsyncContext, Cancelable, Completed, D1, Function, Line, File);

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "Cancel Called. Activity Id: {:16X} Cancelable: {} Completed: {}\n  AsyncContext: {:16X} D1: {:16X}\n  Function: {} Line: {}\n  File: {}\n",
                ActivityId, Cancelable, Completed, (std::uint64_t)AsyncContext, D1, Function, Line, File);
        InvokeKtlTraceCallback(typeCALLED, levelNoise, Dest);
    }
    if (ktl::detail::mirror_to_console())
    {
        std::printf("Cancel Called. Activity Id: %16.1" PRIX64 " Cancelable: %d Completed: %d\n"
                    "\tAsyncContext: %16.1" PRIX64 " D1: %16.1" PRIX64
                    "\n\tFunction: %s Line: %d\n\tFile: %s\n",
                    ActivityId,
                    Cancelable,
                    Completed,
                    (std::uint64_t)AsyncContext,
                    D1,
                    Function,
                    Line,
                    File );
    }
}

/*++
 *
 * Routine Description:
 *      This macros is used to report when an async cancel routine is called.
 *
 * Arguments:
 *      AsyncContext - Supplies the AsyncContext which is normally the this pointer
 *          of the cancel method. The ActivityId is extracted from the AsyncContext
 *          and logged.
 *
 *      Cancelable - Indiates the operaiton was in such a state that it could be
 *          canceled. Note that if this routine calls canncel on another async
 *          context then the return value of Cancel() should be used.
 *
 *      Completed - Indicates of the operaiton was actually completed.  This is
 *          typically the return value of the Complete() method.
 *
 *      D1 - Supplies additional ULONGLONG of information
 *
-*/

#define KTraceCancelCalled(AsyncContext, Cancelable, Completed, D1) \
    __KTraceCancelCalled(AsyncContext, Cancelable, Completed, D1, __FUNCTION__, __LINE__, __FILE__)


inline void
KTraceConfigurationChange(
    /* [in] */ const char* ClassName,
    /* [in] */ void* Context,
    /* [in] */ const char* ParameterName,
    /* [in] */ std::uint64_t OldValue,
    /* [in] */ std::uint64_t NewValue
    )
/*++
 *
 * Routine Description:
 *      This routine is used to log changes to tunable configuration parameters for
 *      component.
 *
 * Arguments:
 *      ClassName - Supplies the class or component name.
 *
 *      Context - Supplies a pointer to indicate where the class is stored.  Provides
 *          context as to which instance was updated.
 *
 *       ParameterName - Supplies the name of the parameter that was changed.
 *
 *       OldValue - Supplies the old setting.
 *
 *       NewValue - Supplies the new setting.
 *
 * Return Value:
 *      None.
 *
 * Note:
 *
-*/
{
    TRACE_EID_TRACE_CONFIG_CHANGE(ClassName, Context, ParameterName, OldValue, NewValue);

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "Configuration parameter changed in class:= {} (Context:={:p}) (Parameter:= {}) (OldValue:={}) (NewValue:={})\n",
                ClassName, Context, ParameterName, static_cast<std::int64_t>(OldValue), static_cast<std::int64_t>(NewValue));
        InvokeKtlTraceCallback(typeCONFIG, levelInfo, Dest);
    }
}
