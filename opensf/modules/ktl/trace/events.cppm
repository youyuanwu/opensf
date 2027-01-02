//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

export module opensf.ktl.trace.events;
import std;

export namespace ktl::detail
{
    // Check the selected provider's mask before evaluating event arguments.
    extern const unsigned trace_groups;

    inline bool trace_enabled(unsigned group) noexcept
    {
        return (trace_groups & group) != 0;
    }
}

export {
inline constexpr int KTRACE_LEVEL_CRITICAL = 1;
inline constexpr int KTRACE_LEVEL_ERROR = 2;
inline constexpr int KTRACE_LEVEL_WARNING = 3;
inline constexpr int KTRACE_LEVEL_INFO = 4;
inline constexpr int KTRACE_LEVEL_VERBOSE = 5;

struct KTraceEvent
{
    int level;
    const char* name;
    const char* format;
    unsigned group;

    bool enabled() const noexcept { return ktl::detail::trace_enabled(group); }
};

std::uint32_t KTraceWrite(const KTraceEvent* event, ...);

// Event Descriptors
inline constexpr KTraceEvent KEID_DBG_PRINTF = {KTRACE_LEVEL_VERBOSE, "Debug.Printf", "%s", 0x001};
inline constexpr KTraceEvent KEID_DBG_FUNCTION_ENTRY = {KTRACE_LEVEL_VERBOSE, "Debug.FunctionEntry", "Entry(Function:%s) (Line:%d) (File:%s)", 0x001};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT = {KTRACE_LEVEL_VERBOSE, "Debug.Checkpoint", "Checkpoint (Id:%d) (Message:=%s) (Function:%s) (Line:%d) (File:%s)", 0x002};
inline constexpr KTraceEvent KEID_DBG_FUNCTION_EXIT = {KTRACE_LEVEL_VERBOSE, "Debug.FunctionExit", "Exit (Function:%s) (NTSTATUS=%8.1X) (Message=%s)", 0x002};
inline constexpr KTraceEvent KEID_MY_MODULE_CHECKPOINTEXAMPLE = {KTRACE_LEVEL_VERBOSE, "MyModule.MyCheckpoint", "MyCheckpoint (CHECPOINTID=%d (NTSTATUS=%8.1X) (Message=%s)", 0x004};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_WDATA = {KTRACE_LEVEL_VERBOSE, "Debug.CheckpointWData", "Checkpoint (Id:%d) (Message:=%s) (Status:=%8.1X) (D1:=%16.1llX) (D2:=%16.1llX) (D3:=%16.1llX) (D4:=%16.1llX) (Function:%s) (Line:%d) (File:%s)", 0x002};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_WSTATUS = {KTRACE_LEVEL_VERBOSE, "Debug.CheckpointWStatus", "Checkpoint (Id:%d) (Message:=%s) (Status:=%8.1X) (Function:%s) (Line:%d) (File:%s)", 0x002};
inline constexpr KTraceEvent KEID_DBG_ERROR_WDATA = {KTRACE_LEVEL_ERROR, "Debug.ErrorWData", "Error (Activity Id: %16.1llX) (Message:=%s) (Status:=%8.1X) (D1:=%16.1llX) (D2:=%16.1llX) (D3:=%16.1llX) (D4:=%16.1llX) (Function:%s) (Line:%d) (File:%s)", 0x008};
inline constexpr KTraceEvent KEID_DBG_ERROR_WSTATUS = {KTRACE_LEVEL_ERROR, "Debug.ErrorWStatus", "Error (Activity Id: %16.1llX) (Message:=%s) (Status:=%8.1X) (Function:%s) (Line:%d) (File:%s)", 0x008};
inline constexpr KTraceEvent KThreadHeldTooLong = {KTRACE_LEVEL_ERROR, "Debug.ThreadHeldTooLong", "Work item held thread too long: %16.1llX", 0x010};
inline constexpr KTraceEvent KSecurityNegotiationSucceeded = {KTRACE_LEVEL_INFO, "Debug.SecurityNegotiationSucceeded", "session %16.1llX(inbound:%d): negotiation succeeded: package:%s, capabilities:%8.1X", 0x020};
inline constexpr KTraceEvent KSecurityNegotiationFailed = {KTRACE_LEVEL_WARNING, "Debug.SecurityNegotiationFailed", "session %16.1llX(inbound:%d): negotiation failed: %8.1X", 0x040};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_AI = {KTRACE_LEVEL_VERBOSE, "Debug.CheckpointAI", "Checkpoint (Activity Id: %16.1llX) (Message:=%s) (Function:%s) (Line:%d) (File:%s)", 0x002};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_WDATA_AI = {KTRACE_LEVEL_VERBOSE, "Debug.CheckpointWDataAI", "Checkpoint (Activity Id: %16.1llX) (Message:=%s) (Status:=%8.1X) (D1:=%16.1llX) (D2:=%16.1llX) (D3:=%16.1llX) (D4:=%16.1llX) (Function:%s) (Line:%d) (File:%s)", 0x002};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_WSTATUS_AI = {KTRACE_LEVEL_VERBOSE, "Debug.CheckpointWStatusAI", "Checkpoint (Activity Id: %16.1llX) (Message:=%s) (Status:=%8.1X) (Function:%s) (Line:%d) (File:%s)", 0x002};
inline constexpr KTraceEvent KEID_DBG_PRINTF_INFORMATIONAL = {KTRACE_LEVEL_INFO, "Debug.PrintfInformational", "%s", 0x020};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_INFORMATIONAL = {KTRACE_LEVEL_INFO, "Debug.CheckpointInformational", "Checkpoint (Activity Id: %16.1llX) (Message:=%s) (Function:%s) (Line:%d) (File:%s)", 0x080};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_WDATA_INFORMATIONAL = {KTRACE_LEVEL_INFO, "Debug.CheckpointWDataInformational", "Checkpoint (Activity Id: %16.1llX) (Message:=%s) (Status:=%8.1X) (D1:=%16.1llX) (D2:=%16.1llX) (D3:=%16.1llX) (D4:=%16.1llX) (Function:%s) (Line:%d) (File:%s)", 0x080};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_WSTATUS_INFORMATIONAL = {KTRACE_LEVEL_INFO, "Debug.CheckpointWStatusInformational", "Checkpoint (Activity Id: %16.1llX) (Message:=%s) (Status:=%8.1X) (Function:%s) (Line:%d) (File:%s)", 0x080};
inline constexpr KTraceEvent KEID_ERR_OUT_OF_MEMORY = {KTRACE_LEVEL_WARNING, "Error.OutOfMemory", "Out of memory. (Activity Id: %16.1llX) (Status:=%8.1X) (Context:=%16.1llX) (D1:=%16.1llX) (D2:=%16.1llX)(Function:%s) (Line:%d) (File:%s)", 0x100};
inline constexpr KTraceEvent KEID_FAILED_ASYNC_REQUEST = {KTRACE_LEVEL_WARNING, "Error.FailedAsyncRequest", "An Async request was failed. (Activity Id: %16.1llX) (Status:=%8.1X) (AsyncContext:=%16.1llX) (D1:=%16.1llX) (D2:=%16.1llX)(Function:%s) (Line:%d) (File:%s)", 0x100};
inline constexpr KTraceEvent KEID_TRACE_CANCEL_CALLED = {KTRACE_LEVEL_INFO, "Trace.CancelCalled", "Cancel called (Activity Id: %16.1llX) (AsyncContext:=%16.1llX) (Operation Cancelable:=%d) (Operation Completed:=%d) (D1:=%16.1llX)(Function:%s) (Line:%d) (File:%s)", 0x200};
inline constexpr KTraceEvent KEID_TRACE_CONFIG_CHANGE = {KTRACE_LEVEL_INFO, "Trace.ConfigChange", "Configuration parameter changed in class:= %s (Context:=%16.1llX) (Parameter:= %s) (OldValue:=%lld) (NewValue:=%lld)", 0x400};
}
