// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.

export module opensf.ktl.trace;
import std;
export import opensf.ktl.trace.events;
export import opensf.ktl.async;

export {
using KtlTraceCallback = void (*)(const wchar_t* type, std::uint16_t level, const char* text);
void RegisterKtlTraceCallback(KtlTraceCallback callback);
bool IsKtlTraceCallbackEnabled();
void InvokeKtlTraceCallback(const wchar_t* type, std::uint16_t level, const char* text);
extern volatile bool KDbgMirrorToDebugger;

class KDbgFuncTracker
{
public:
    KDbgFuncTracker(const char* function, int line, const char* file);
    void SetStatus(ktl::StatusCode code, const char* message);
    ~KDbgFuncTracker();

private:
    ktl::StatusCode _ExitCode = ktl::status::success;
    const char* _FuncName;
    const char* _Message = "";
};
inline constexpr wchar_t typeCALLED[] = L"CALLED";
inline constexpr wchar_t typeWDATA[] = L"WDATA";
inline constexpr wchar_t typeWSTATUS[] = L"WSTATUS";
inline constexpr wchar_t typePRINTF[] = L".PRINTF";
inline constexpr wchar_t typeCHECKPOINT[] = L".CHECKPOINT";
inline constexpr wchar_t typeINFORMATIONAL[] = L"INFORMATIONAL";
inline constexpr wchar_t typeREQUEST[] = L"REQUEST";
inline constexpr wchar_t typeERROR[] = L"ERROR";
inline constexpr wchar_t typeCONFIG[] = L"CONFIG";
inline constexpr int levelSilent = 0;
inline constexpr int levelCritical = 1;
inline constexpr int levelError = 2;
inline constexpr int levelWarning = 3;
inline constexpr int levelInfo = 4;
inline constexpr int levelNoise = 5;
inline constexpr int levelAll = 99;

ktl::StatusCode KDbgPrintf(const char *Fmt, ...);

ktl::StatusCode KDbgPrintfVarArgs(const char *Fmt, std::va_list Args);

ktl::StatusCode KDbgPrintfInformational(const char *Fmt, ...);

void KDbgCheckpoint(std::uint32_t Id, const char* Message,
    const char* Func = __builtin_FUNCTION(), int Line = __builtin_LINE(), const char* File = __builtin_FILE());

void KDbgCheckpoint(KActivityId Id, const char* Message,
    const char* Func = __builtin_FUNCTION(), int Line = __builtin_LINE(), const char* File = __builtin_FILE());

void KDbgCheckpointInformational(KActivityId Id, const char* Message,
    const char* Func = __builtin_FUNCTION(), int Line = __builtin_LINE(), const char* File = __builtin_FILE());

void KDbgCheckpointWData(std::uint32_t Id, const char* Message, ktl::StatusCode Status, std::uint64_t D1, std::uint64_t D2, std::uint64_t D3, std::uint64_t D4,
    const char* Func = __builtin_FUNCTION(), int Line = __builtin_LINE(), const char* File = __builtin_FILE());

void KDbgCheckpointWData(KActivityId Id, const char* Message, ktl::StatusCode Status, std::uint64_t D1, std::uint64_t D2, std::uint64_t D3, std::uint64_t D4,
    const char* Func = __builtin_FUNCTION(), int Line = __builtin_LINE(), const char* File = __builtin_FILE());

void KDbgCheckpointWDataInformational(KActivityId Id, const char* Message, ktl::StatusCode Status, std::uint64_t D1, std::uint64_t D2, std::uint64_t D3, std::uint64_t D4,
    const char* Func = __builtin_FUNCTION(), int Line = __builtin_LINE(), const char* File = __builtin_FILE());

void KDbgCheckpointWStatus(std::uint32_t Id, const char* Message, ktl::StatusCode Status,
    const char* Func = __builtin_FUNCTION(), int Line = __builtin_LINE(), const char* File = __builtin_FILE());

void KDbgCheckpointWStatus(KActivityId Id, const char* Message, ktl::StatusCode Status,
    const char* Func = __builtin_FUNCTION(), int Line = __builtin_LINE(), const char* File = __builtin_FILE());

void KDbgCheckpointWStatusInformational(KActivityId Id, const char* Message, ktl::StatusCode Status,
    const char* Func = __builtin_FUNCTION(), int Line = __builtin_LINE(), const char* File = __builtin_FILE());

void KDbgErrorWData(KActivityId Id, const char* Message, ktl::StatusCode Status, std::uint64_t D1, std::uint64_t D2, std::uint64_t D3, std::uint64_t D4,
    const char* Func = __builtin_FUNCTION(), int Line = __builtin_LINE(), const char* File = __builtin_FILE());

void KDbgErrorWStatus(KActivityId Id, const char* Message, ktl::StatusCode Status,
    const char* Func = __builtin_FUNCTION(), int Line = __builtin_LINE(), const char* File = __builtin_FILE());

void KTraceOutOfMemory(KActivityId ActivityId, ktl::StatusCode Status, void* ContextPointer, std::uint64_t D1, std::uint64_t D2,
    const char* Function = __builtin_FUNCTION(), int Line = __builtin_LINE(), const char* File = __builtin_FILE());

void KTraceFailedAsyncRequest(ktl::StatusCode Status, KAsyncContextBase *AsyncContext, std::uint64_t D1, std::uint64_t D2,
    const char* Function = __builtin_FUNCTION(), int Line = __builtin_LINE(), const char* File = __builtin_FILE());

void KTraceCancelCalled(KAsyncContextBase *AsyncContext, bool Cancelable, bool Completed, std::uint64_t D1,
    const char* Function = __builtin_FUNCTION(), int Line = __builtin_LINE(), const char* File = __builtin_FILE());

void KTraceConfigurationChange(const char* ClassName, void* Context, const char* ParameterName, std::uint64_t OldValue, std::uint64_t NewValue);
}
