/*++

    (c) 2011 by Microsoft Corp. All Rights Reserved.

    KTrace.cpp

    Description:
      Kernel Tempate Library (KTL) system instance base class

      Implement trace support functions

    History:
      alanwar          28-July-2017         Initial version.

--*/

module;
#include <cinttypes>
#include <cstdarg>

module opensf.ktl.trace;
import std;

namespace
{
    std::atomic<KtlTraceCallback> traceCallback{nullptr};
}

#if DBG
volatile bool KDbgMirrorToDebugger = true;
#else
volatile bool KDbgMirrorToDebugger = false;
#endif

void RegisterKtlTraceCallback(KtlTraceCallback callback)
{
    traceCallback.store(callback);
}

bool IsKtlTraceCallbackEnabled()
{
    return traceCallback.load() != nullptr;
}

void InvokeKtlTraceCallback(const wchar_t* type, std::uint16_t level, const char* text)
{
    if (auto callback = traceCallback.load()) { callback(type, level, text); }
}

KDbgFuncTracker::KDbgFuncTracker(const char* function, int line, const char* file)
    : _FuncName(function)
{
    if (KEID_DBG_FUNCTION_ENTRY.enabled()) { KTraceWrite(&KEID_DBG_FUNCTION_ENTRY, function, line, file); }
}

void KDbgFuncTracker::SetStatus(ktl::StatusCode code, const char* message)
{
    _ExitCode = code;
    _Message = message;
}

KDbgFuncTracker::~KDbgFuncTracker()
{
    if (KEID_DBG_FUNCTION_EXIT.enabled()) { KTraceWrite(&KEID_DBG_FUNCTION_EXIT, _FuncName, _ExitCode, _Message); }
}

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

    template<std::size_t N, class... Args>
    void format_trace(char (&buffer)[N], std::format_string<Args...> format, Args&&... args)
    {
        auto result = std::format_to_n(buffer, N - 1, format, std::forward<Args>(args)...);
        *result.out = '\0';
    }

    template<std::size_t N>
    ktl::StatusCode vformat_trace(char (&buffer)[N], char const* format, std::va_list args)
    {
        auto length = std::vsnprintf(buffer, N, format, args);
        if (length < 0) { buffer[0] = '\0'; }
        // Trace callers expect HRESULT_FROM_WIN32(ERROR_INSUFFICIENT_BUFFER), not STATUS_BUFFER_TOO_SMALL.
        constexpr auto truncated = static_cast<ktl::StatusCode>(0x8007007au);
        return length < 0 || static_cast<std::size_t>(length) >= N ? truncated : ktl::status::success;
    }
}

ktl::StatusCode KDbgPrintf(const char *Fmt, ...)
{
    char Dest[512];
    std::va_list args;
    va_start(args, Fmt);

    ktl::StatusCode Res = ktl::detail::vformat_trace(Dest, Fmt, args);
    va_end(args);
    if (KEID_DBG_PRINTF.enabled())
    {
        KTraceWrite(&KEID_DBG_PRINTF, Dest);
    }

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

ktl::StatusCode KDbgPrintfVarArgs(const char *Fmt, std::va_list Args)
{
    char Dest[512];

    ktl::StatusCode Res = ktl::detail::vformat_trace(Dest, Fmt, Args);
    if (KEID_DBG_PRINTF.enabled())
    {
        KTraceWrite(&KEID_DBG_PRINTF, Dest);
    }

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

ktl::StatusCode KDbgPrintfInformational(const char *Fmt, ...)
{
    char Dest[512];
    std::va_list args;
    va_start(args, Fmt);

    ktl::StatusCode Res = ktl::detail::vformat_trace(Dest, Fmt, args);
    va_end(args);
    if (KEID_DBG_PRINTF_INFORMATIONAL.enabled())
    {
        KTraceWrite(&KEID_DBG_PRINTF_INFORMATIONAL, Dest);
    }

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

void KDbgCheckpoint(std::uint32_t Id, const char* Message, const char* Func, int Line, const char* File)
{
    if (KEID_DBG_CHECKPOINT.enabled())
    {
        KTraceWrite(&KEID_DBG_CHECKPOINT, Id, Message, Func, Line, File);
    }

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

void KDbgCheckpoint(KActivityId Id, const char* Message, const char* Func, int Line, const char* File)
{
    if (KEID_DBG_CHECKPOINT_AI.enabled())
    {
        KTraceWrite(&KEID_DBG_CHECKPOINT_AI, Id.Get(), Message, Func, Line, File);
    }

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

void KDbgCheckpointInformational(KActivityId Id, const char* Message, const char* Func, int Line, const char* File)
{
    if (KEID_DBG_CHECKPOINT_INFORMATIONAL.enabled())
    {
        KTraceWrite(&KEID_DBG_CHECKPOINT_INFORMATIONAL, Id.Get(), Message, Func, Line, File);
    }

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

void KDbgCheckpointWData(std::uint32_t Id, const char* Message, ktl::StatusCode Status, std::uint64_t D1, std::uint64_t D2, std::uint64_t D3, std::uint64_t D4, const char* Func, int Line, const char* File)
{
    if (KEID_DBG_CHECKPOINT_WDATA.enabled())
    {
        KTraceWrite(&KEID_DBG_CHECKPOINT_WDATA, Id, Message, Status, D1, D2, D3, D4, Func, Line, File);
    }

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

void KDbgCheckpointWData(KActivityId Id, const char* Message, ktl::StatusCode Status, std::uint64_t D1, std::uint64_t D2, std::uint64_t D3, std::uint64_t D4, const char* Func, int Line, const char* File)
{
    if (KEID_DBG_CHECKPOINT_WDATA_AI.enabled())
    {
        KTraceWrite(&KEID_DBG_CHECKPOINT_WDATA_AI, Id.Get(), Message, Status, D1, D2, D3, D4, Func, Line, File);
    }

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

void KDbgCheckpointWDataInformational(KActivityId Id, const char* Message, ktl::StatusCode Status, std::uint64_t D1, std::uint64_t D2, std::uint64_t D3, std::uint64_t D4, const char* Func, int Line, const char* File)
{
    if (KEID_DBG_CHECKPOINT_WDATA_INFORMATIONAL.enabled())
    {
        KTraceWrite(&KEID_DBG_CHECKPOINT_WDATA_INFORMATIONAL, Id.Get(), Message, Status, D1, D2, D3, D4, Func, Line, File);
    }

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

void KDbgCheckpointWStatus(std::uint32_t Id, const char* Message, ktl::StatusCode Status, const char* Func, int Line, const char* File)
{
    if (KEID_DBG_CHECKPOINT_WSTATUS.enabled())
    {
        KTraceWrite(&KEID_DBG_CHECKPOINT_WSTATUS, Id, Message, Status, Func, Line, File);
    }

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

void KDbgCheckpointWStatus(KActivityId Id, const char* Message, ktl::StatusCode Status, const char* Func, int Line, const char* File)
{
    if (KEID_DBG_CHECKPOINT_WSTATUS_AI.enabled())
    {
        KTraceWrite(&KEID_DBG_CHECKPOINT_WSTATUS_AI, Id.Get(), Message, Status, Func, Line, File);
    }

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

void KDbgCheckpointWStatusInformational(KActivityId Id, const char* Message, ktl::StatusCode Status, const char* Func, int Line, const char* File)
{
    if (KEID_DBG_CHECKPOINT_WSTATUS_INFORMATIONAL.enabled())
    {
        KTraceWrite(&KEID_DBG_CHECKPOINT_WSTATUS_INFORMATIONAL, Id.Get(), Message, Status, Func, Line, File);
    }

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

void KDbgErrorWData(KActivityId Id, const char* Message, ktl::StatusCode Status, std::uint64_t D1, std::uint64_t D2, std::uint64_t D3, std::uint64_t D4, const char* Func, int Line, const char* File)
{
    if (KEID_DBG_ERROR_WDATA.enabled())
    {
        KTraceWrite(&KEID_DBG_ERROR_WDATA, Id.Get(), Message, Status, D1, D2, D3, D4, Func, Line, File);
    }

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

void KDbgErrorWStatus(KActivityId Id, const char* Message, ktl::StatusCode Status, const char* Func, int Line, const char* File)
{
    if (KEID_DBG_ERROR_WSTATUS.enabled())
    {
        KTraceWrite(&KEID_DBG_ERROR_WSTATUS, Id.Get(), Message, Status, Func, Line, File);
    }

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

void KTraceOutOfMemory(KActivityId ActivityId, ktl::StatusCode Status, void* ContextPointer, std::uint64_t D1, std::uint64_t D2, const char* Function, int Line, const char* File)
{
    if (KEID_ERR_OUT_OF_MEMORY.enabled())
    {
        KTraceWrite(&KEID_ERR_OUT_OF_MEMORY, ActivityId.Get(), Status, ContextPointer, D1, D2, Function, Line, File);
    }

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

void KTraceFailedAsyncRequest(ktl::StatusCode Status, KAsyncContextBase *AsyncContext, std::uint64_t D1, std::uint64_t D2, const char* Function, int Line, const char* File)
{
    std::uint64_t ActivityId = AsyncContext == nullptr ? 0 : AsyncContext->GetActivityId().Get();

    if (KEID_FAILED_ASYNC_REQUEST.enabled())
    {
        KTraceWrite(&KEID_FAILED_ASYNC_REQUEST, ActivityId, Status, AsyncContext, D1, D2, Function, Line, File);
    }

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

void KTraceCancelCalled(KAsyncContextBase *AsyncContext, bool Cancelable, bool Completed, std::uint64_t D1, const char* Function, int Line, const char* File)
{
    std::uint64_t ActivityId = AsyncContext == nullptr ? 0 : AsyncContext->GetActivityId().Get();
    if (KEID_TRACE_CANCEL_CALLED.enabled())
    {
        KTraceWrite(&KEID_TRACE_CANCEL_CALLED, ActivityId, AsyncContext, Cancelable, Completed, D1, Function, Line, File);
    }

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

void KTraceConfigurationChange(const char* ClassName, void* Context, const char* ParameterName, std::uint64_t OldValue, std::uint64_t NewValue)
{
    if (KEID_TRACE_CONFIG_CHANGE.enabled())
    {
        KTraceWrite(&KEID_TRACE_CONFIG_CHANGE, ClassName, Context, ParameterName, OldValue, NewValue);
    }

    if (IsKtlTraceCallbackEnabled())
    {
        char Dest[512];
        ktl::detail::format_trace(Dest,
                "Configuration parameter changed in class:= {} (Context:={:p}) (Parameter:= {}) (OldValue:={}) (NewValue:={})\n",
                ClassName, Context, ParameterName, static_cast<std::int64_t>(OldValue), static_cast<std::int64_t>(NewValue));
        InvokeKtlTraceCallback(typeCONFIG, levelInfo, Dest);
    }
}
