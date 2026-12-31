//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

#include <cstdint>

namespace ktl::detail
{
    // Check the selected provider's mask before evaluating event arguments.
    extern const unsigned trace_groups;

    inline bool trace_enabled(unsigned group) noexcept
    {
        return (trace_groups & group) != 0;
    }
}

#define KTRACE_LEVEL_CRITICAL 1
#define KTRACE_LEVEL_ERROR    2
#define KTRACE_LEVEL_WARNING  3
#define KTRACE_LEVEL_INFO     4
#define KTRACE_LEVEL_VERBOSE  5

struct KTraceEvent
{
    int level;
    const char* name;
    const char* format;
};

std::uint32_t KTraceWrite(const KTraceEvent* event, ...);

// Event Descriptors
inline constexpr KTraceEvent KEID_DBG_PRINTF = {KTRACE_LEVEL_VERBOSE, "Debug.Printf", "%s"};
inline constexpr KTraceEvent KEID_DBG_FUNCTION_ENTRY = {KTRACE_LEVEL_VERBOSE, "Debug.FunctionEntry", "Entry(Function:%s) (Line:%d) (File:%s)"};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT = {KTRACE_LEVEL_VERBOSE, "Debug.Checkpoint", "Checkpoint (Id:%d) (Message:=%s) (Function:%s) (Line:%d) (File:%s)"};
inline constexpr KTraceEvent KEID_DBG_FUNCTION_EXIT = {KTRACE_LEVEL_VERBOSE, "Debug.FunctionExit", "Exit (Function:%s) (NTSTATUS=%8.1X) (Message=%s)"};
inline constexpr KTraceEvent KEID_MY_MODULE_CHECKPOINTEXAMPLE = {KTRACE_LEVEL_VERBOSE, "MyModule.MyCheckpoint", "MyCheckpoint (CHECPOINTID=%d (NTSTATUS=%8.1X) (Message=%s)"};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_WDATA = {KTRACE_LEVEL_VERBOSE, "Debug.CheckpointWData", "Checkpoint (Id:%d) (Message:=%s) (Status:=%8.1X) (D1:=%16.1llX) (D2:=%16.1llX) (D3:=%16.1llX) (D4:=%16.1llX) (Function:%s) (Line:%d) (File:%s)"};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_WSTATUS = {KTRACE_LEVEL_VERBOSE, "Debug.CheckpointWStatus", "Checkpoint (Id:%d) (Message:=%s) (Status:=%8.1X) (Function:%s) (Line:%d) (File:%s)"};
inline constexpr KTraceEvent KEID_DBG_ERROR_WDATA = {KTRACE_LEVEL_ERROR, "Debug.ErrorWData", "Error (Activity Id: %16.1llX) (Message:=%s) (Status:=%8.1X) (D1:=%16.1llX) (D2:=%16.1llX) (D3:=%16.1llX) (D4:=%16.1llX) (Function:%s) (Line:%d) (File:%s)"};
inline constexpr KTraceEvent KEID_DBG_ERROR_WSTATUS = {KTRACE_LEVEL_ERROR, "Debug.ErrorWStatus", "Error (Activity Id: %16.1llX) (Message:=%s) (Status:=%8.1X) (Function:%s) (Line:%d) (File:%s)"};
inline constexpr KTraceEvent KThreadHeldTooLong = {KTRACE_LEVEL_ERROR, "Debug.ThreadHeldTooLong", "Work item held thread too long: %16.1llX"};
inline constexpr KTraceEvent KSecurityNegotiationSucceeded = {KTRACE_LEVEL_INFO, "Debug.SecurityNegotiationSucceeded", "session %16.1llX(inbound:%d): negotiation succeeded: package:%s, capabilities:%8.1X"};
inline constexpr KTraceEvent KSecurityNegotiationFailed = {KTRACE_LEVEL_WARNING, "Debug.SecurityNegotiationFailed", "session %16.1llX(inbound:%d): negotiation failed: %8.1X"};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_AI = {KTRACE_LEVEL_VERBOSE, "Debug.CheckpointAI", "Checkpoint (Activity Id: %16.1llX) (Message:=%s) (Function:%s) (Line:%d) (File:%s)"};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_WDATA_AI = {KTRACE_LEVEL_VERBOSE, "Debug.CheckpointWDataAI", "Checkpoint (Activity Id: %16.1llX) (Message:=%s) (Status:=%8.1X) (D1:=%16.1llX) (D2:=%16.1llX) (D3:=%16.1llX) (D4:=%16.1llX) (Function:%s) (Line:%d) (File:%s)"};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_WSTATUS_AI = {KTRACE_LEVEL_VERBOSE, "Debug.CheckpointWStatusAI", "Checkpoint (Activity Id: %16.1llX) (Message:=%s) (Status:=%8.1X) (Function:%s) (Line:%d) (File:%s)"};
inline constexpr KTraceEvent KEID_DBG_PRINTF_INFORMATIONAL = {KTRACE_LEVEL_INFO, "Debug.PrintfInformational", "%s"};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_INFORMATIONAL = {KTRACE_LEVEL_INFO, "Debug.CheckpointInformational", "Checkpoint (Activity Id: %16.1llX) (Message:=%s) (Function:%s) (Line:%d) (File:%s)"};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_WDATA_INFORMATIONAL = {KTRACE_LEVEL_INFO, "Debug.CheckpointWDataInformational", "Checkpoint (Activity Id: %16.1llX) (Message:=%s) (Status:=%8.1X) (D1:=%16.1llX) (D2:=%16.1llX) (D3:=%16.1llX) (D4:=%16.1llX) (Function:%s) (Line:%d) (File:%s)"};
inline constexpr KTraceEvent KEID_DBG_CHECKPOINT_WSTATUS_INFORMATIONAL = {KTRACE_LEVEL_INFO, "Debug.CheckpointWStatusInformational", "Checkpoint (Activity Id: %16.1llX) (Message:=%s) (Status:=%8.1X) (Function:%s) (Line:%d) (File:%s)"};
inline constexpr KTraceEvent KEID_ERR_OUT_OF_MEMORY = {KTRACE_LEVEL_WARNING, "Error.OutOfMemory", "Out of memory. (Activity Id: %16.1llX) (Status:=%8.1X) (Context:=%16.1llX) (D1:=%16.1llX) (D2:=%16.1llX)(Function:%s) (Line:%d) (File:%s)"};
inline constexpr KTraceEvent KEID_FAILED_ASYNC_REQUEST = {KTRACE_LEVEL_WARNING, "Error.FailedAsyncRequest", "An Async request was failed. (Activity Id: %16.1llX) (Status:=%8.1X) (AsyncContext:=%16.1llX) (D1:=%16.1llX) (D2:=%16.1llX)(Function:%s) (Line:%d) (File:%s)"};
inline constexpr KTraceEvent KEID_TRACE_CANCEL_CALLED = {KTRACE_LEVEL_INFO, "Trace.CancelCalled", "Cancel called (Activity Id: %16.1llX) (AsyncContext:=%16.1llX) (Operation Cancelable:=%d) (Operation Completed:=%d) (D1:=%16.1llX)(Function:%s) (Line:%d) (File:%s)"};
inline constexpr KTraceEvent KEID_TRACE_CONFIG_CHANGE = {KTRACE_LEVEL_INFO, "Trace.ConfigChange", "Configuration parameter changed in class:= %s (Context:=%16.1llX) (Parameter:= %s) (OldValue:=%lld) (NewValue:=%lld)"};


// Event Macros

// Event Macro for EID_DBG_PRINTF
#define TRACE_EID_DBG_PRINTF(Value)\
        ktl::detail::trace_enabled(0x001) ?\
        KTraceWrite(&KEID_DBG_PRINTF, Value)\
        : 0L

// Event Macro for EID_DBG_FUNCTION_ENTRY
#define TRACE_EID_DBG_FUNCTION_ENTRY(Function, Line, File)\
        ktl::detail::trace_enabled(0x001) ?\
        KTraceWrite(&KEID_DBG_FUNCTION_ENTRY, Function, Line, File)\
        : 0L

// Event Macro for EID_DBG_CHECKPOINT
#define TRACE_EID_DBG_CHECKPOINT(CheckpointId, Message, Function, Line, File)\
        ktl::detail::trace_enabled(0x002) ?\
        KTraceWrite(&KEID_DBG_CHECKPOINT, CheckpointId, Message, Function, Line, File)\
        : 0L

// Event Macro for EID_DBG_FUNCTION_EXIT
#define TRACE_EID_DBG_FUNCTION_EXIT(Function, Status, Message)\
        ktl::detail::trace_enabled(0x002) ?\
        KTraceWrite(&KEID_DBG_FUNCTION_EXIT, Function, Status, Message)\
        : 0L

// Event Macro for EID_MY_MODULE_CHECKPOINTEXAMPLE
#define TRACE_EID_MY_MODULE_CHECKPOINTEXAMPLE(CheckpointId, Status, Message)\
        ktl::detail::trace_enabled(0x004) ?\
        KTraceWrite(&KEID_MY_MODULE_CHECKPOINTEXAMPLE, CheckpointId, Status, Message)\
        : 0L

// Event Macro for EID_DBG_CHECKPOINT_WDATA
#define TRACE_EID_DBG_CHECKPOINT_WDATA(CheckpointId, Message, Status, D1, D2, D3, D4, Function, Line, File)\
        ktl::detail::trace_enabled(0x002) ?\
        KTraceWrite(&KEID_DBG_CHECKPOINT_WDATA, CheckpointId, Message, Status, D1, D2, D3, D4, Function, Line, File)\
        : 0L

// Event Macro for EID_DBG_CHECKPOINT_WSTATUS
#define TRACE_EID_DBG_CHECKPOINT_WSTATUS(CheckpointId, Message, Status, Function, Line, File)\
        ktl::detail::trace_enabled(0x002) ?\
        KTraceWrite(&KEID_DBG_CHECKPOINT_WSTATUS, CheckpointId, Message, Status, Function, Line, File)\
        : 0L

// Event Macro for EID_DBG_ERROR_WDATA
#define TRACE_EID_DBG_ERROR_WDATA(ActivityId, Message, Status, D1, D2, D3, D4, Function, Line, File)\
        ktl::detail::trace_enabled(0x008) ?\
        KTraceWrite(&KEID_DBG_ERROR_WDATA, ActivityId, Message, Status, D1, D2, D3, D4, Function, Line, File)\
        : 0L

//
// Event Macro for EID_DBG_ERROR_WSTATUS
//
#define TRACE_EID_DBG_ERROR_WSTATUS(ActivityId, Message, Status, D1, D2, D3, D4, Function, Line, File)\
        ktl::detail::trace_enabled(0x008) ?\
        KTraceWrite(&KEID_DBG_ERROR_WSTATUS, ActivityId, Message, Status, Function, Line, File)\
        : 0L

// Event Macro for ThreadHeldTooLong
#define TRACE_ThreadHeldTooLong(Value)\
        ktl::detail::trace_enabled(0x010) ?\
        KTraceWrite(&KThreadHeldTooLong, Value)\
        : 0L

// Event Macro for SecurityNegotiationSucceeded
#define TRACE_SecurityNegotiationSucceeded(traceId, inbound, packageName, capabilities)\
        ktl::detail::trace_enabled(0x020) ?\
        KTraceWrite(&KSecurityNegotiationSucceeded, traceId, inbound, packageName, capabilities)\
        : 0L

// Event Macro for SecurityNegotiationFailed
#define TRACE_SecurityNegotiationFailed(traceId, inbound, error)\
        ktl::detail::trace_enabled(0x040) ?\
        KTraceWrite(&KSecurityNegotiationFailed, traceId, inbound, error)\
        : 0L

// Event Macro for EID_DBG_CHECKPOINT_AI
#define TRACE_EID_DBG_CHECKPOINT_AI(ActivityId, Message, Function, Line, File)\
        ktl::detail::trace_enabled(0x002) ?\
        KTraceWrite(&KEID_DBG_CHECKPOINT_AI, ActivityId, Message, Function, Line, File)\
        : 0L

// Event Macro for EID_DBG_CHECKPOINT_WDATA_AI
#define TRACE_EID_DBG_CHECKPOINT_WDATA_AI(ActivityId, Message, Status, D1, D2, D3, D4, Function, Line, File)\
        ktl::detail::trace_enabled(0x002) ?\
        KTraceWrite(&KEID_DBG_CHECKPOINT_WDATA_AI, ActivityId, Message, Status, D1, D2, D3, D4, Function, Line, File)\
        : 0L

// Event Macro for EID_DBG_CHECKPOINT_WSTATUS_AI
#define TRACE_EID_DBG_CHECKPOINT_WSTATUS_AI(ActivityId, Message, Status, Function, Line, File)\
        ktl::detail::trace_enabled(0x002) ?\
        KTraceWrite(&KEID_DBG_CHECKPOINT_WSTATUS_AI, ActivityId, Message, Status, Function, Line, File)\
        : 0L

// Event Macro for EID_DBG_PRINTF_INFORMATIONAL
#define TRACE_EID_DBG_PRINTF_INFORMATIONAL(Value)\
        ktl::detail::trace_enabled(0x020) ?\
        KTraceWrite(&KEID_DBG_PRINTF_INFORMATIONAL, Value)\
        : 0L

// Event Macro for EID_DBG_CHECKPOINT_INFORMATIONAL
#define TRACE_EID_DBG_CHECKPOINT_INFORMATIONAL(ActivityId, Message, Function, Line, File)\
        ktl::detail::trace_enabled(0x080) ?\
        KTraceWrite(&KEID_DBG_CHECKPOINT_INFORMATIONAL, ActivityId, Message, Function, Line, File)\
        : 0L

// Event Macro for EID_DBG_CHECKPOINT_WDATA_INFORMATIONAL
#define TRACE_EID_DBG_CHECKPOINT_WDATA_INFORMATIONAL(ActivityId, Message, Status, D1, D2, D3, D4, Function, Line, File)\
        ktl::detail::trace_enabled(0x080) ?\
        KTraceWrite(&KEID_DBG_CHECKPOINT_WDATA_INFORMATIONAL, ActivityId, Message, Status, D1, D2, D3, D4, Function, Line, File)\
        : 0L

// Event Macro for EID_DBG_CHECKPOINT_WSTATUS_INFORMATIONAL
#define TRACE_EID_DBG_CHECKPOINT_WSTATUS_INFORMATIONAL(ActivityId, Message, Status, Function, Line, File)\
        ktl::detail::trace_enabled(0x080) ?\
        KTraceWrite(&KEID_DBG_CHECKPOINT_WSTATUS_INFORMATIONAL, ActivityId, Message, Status, Function, Line, File)\
        : 0L

// Event Macro for EID_ERR_OUT_OF_MEMORY
#define TRACE_EID_ERR_OUT_OF_MEMORY(ActivityId, Status, ContextPointer, D1, D2, Function, Line, File)\
        ktl::detail::trace_enabled(0x100) ?\
        KTraceWrite(&KEID_ERR_OUT_OF_MEMORY, ActivityId, Status, ContextPointer, D1, D2, Function, Line, File)\
        : 0L

// Event Macro for EID_FAILED_ASYNC_REQUEST
#define TRACE_EID_FAILED_ASYNC_REQUEST(ActivityId, Status, ContextPointer, D1, D2, Function, Line, File)\
        ktl::detail::trace_enabled(0x100) ?\
        KTraceWrite(&KEID_FAILED_ASYNC_REQUEST, ActivityId, Status, ContextPointer, D1, D2, Function, Line, File)\
        : 0L

// Event Macro for EID_TRACE_CANCEL_CALLED
#define TRACE_EID_TRACE_CANCEL_CALLED(ActivityId, ContextPointer, Cancelable, Completed, D1, Function, Line, File)\
        ktl::detail::trace_enabled(0x200) ?\
        KTraceWrite(&KEID_TRACE_CANCEL_CALLED, ActivityId, ContextPointer, Cancelable, Completed, D1, Function, Line, File)\
        : 0L

// Event Macro for EID_TRACE_CONFIG_CHANGE
#define TRACE_EID_TRACE_CONFIG_CHANGE(ClassName, ContextPointer, ParameterName, OldValue, NewValue)\
        ktl::detail::trace_enabled(0x400) ?\
        KTraceWrite(&KEID_TRACE_CONFIG_CHANGE, ClassName, ContextPointer, ParameterName, OldValue, NewValue)\
        : 0L
