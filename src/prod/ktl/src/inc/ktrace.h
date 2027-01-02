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

import opensf.ktl.trace;

#if DBG
#define KTRACE_DEBUG
#endif
#ifdef KTRACE_DEBUG
#define KDbgEntry()                                 KDbgFuncTracker __dbg_tracker(__FUNCTION__, __LINE__, __FILE__)
#define KDbgExit(StatusCode, Message)               __dbg_tracker.SetStatus(StatusCode, Message)
#else
#define KDbgEntry()
#define KDbgExit(StatusCode, Message)
#endif

// Preserve lazy argument evaluation for legacy event call sites.
#define TRACE_EID_DBG_PRINTF(Value) \
    (KEID_DBG_PRINTF.enabled() ? KTraceWrite(&KEID_DBG_PRINTF, Value) : 0L)
#define TRACE_EID_DBG_FUNCTION_ENTRY(Function, Line, File) \
    (KEID_DBG_FUNCTION_ENTRY.enabled() ? KTraceWrite(&KEID_DBG_FUNCTION_ENTRY, Function, Line, File) : 0L)
#define TRACE_EID_DBG_CHECKPOINT(CheckpointId, Message, Function, Line, File) \
    (KEID_DBG_CHECKPOINT.enabled() ? KTraceWrite(&KEID_DBG_CHECKPOINT, CheckpointId, Message, Function, Line, File) : 0L)
#define TRACE_EID_DBG_FUNCTION_EXIT(Function, Status, Message) \
    (KEID_DBG_FUNCTION_EXIT.enabled() ? KTraceWrite(&KEID_DBG_FUNCTION_EXIT, Function, Status, Message) : 0L)
#define TRACE_EID_MY_MODULE_CHECKPOINTEXAMPLE(CheckpointId, Status, Message) \
    (KEID_MY_MODULE_CHECKPOINTEXAMPLE.enabled() ? KTraceWrite(&KEID_MY_MODULE_CHECKPOINTEXAMPLE, CheckpointId, Status, Message) : 0L)
#define TRACE_EID_DBG_CHECKPOINT_WDATA(CheckpointId, Message, Status, D1, D2, D3, D4, Function, Line, File) \
    (KEID_DBG_CHECKPOINT_WDATA.enabled() ? KTraceWrite(&KEID_DBG_CHECKPOINT_WDATA, CheckpointId, Message, Status, D1, D2, D3, D4, Function, Line, File) : 0L)
#define TRACE_EID_DBG_CHECKPOINT_WSTATUS(CheckpointId, Message, Status, Function, Line, File) \
    (KEID_DBG_CHECKPOINT_WSTATUS.enabled() ? KTraceWrite(&KEID_DBG_CHECKPOINT_WSTATUS, CheckpointId, Message, Status, Function, Line, File) : 0L)
#define TRACE_EID_DBG_ERROR_WDATA(ActivityId, Message, Status, D1, D2, D3, D4, Function, Line, File) \
    (KEID_DBG_ERROR_WDATA.enabled() ? KTraceWrite(&KEID_DBG_ERROR_WDATA, ActivityId, Message, Status, D1, D2, D3, D4, Function, Line, File) : 0L)
#define TRACE_EID_DBG_ERROR_WSTATUS(ActivityId, Message, Status, D1, D2, D3, D4, Function, Line, File) \
    (KEID_DBG_ERROR_WSTATUS.enabled() ? KTraceWrite(&KEID_DBG_ERROR_WSTATUS, ActivityId, Message, Status, Function, Line, File) : 0L)
#define TRACE_ThreadHeldTooLong(Value) \
    (KThreadHeldTooLong.enabled() ? KTraceWrite(&KThreadHeldTooLong, Value) : 0L)
#define TRACE_SecurityNegotiationSucceeded(traceId, inbound, packageName, capabilities) \
    (KSecurityNegotiationSucceeded.enabled() ? KTraceWrite(&KSecurityNegotiationSucceeded, traceId, inbound, packageName, capabilities) : 0L)
#define TRACE_SecurityNegotiationFailed(traceId, inbound, error) \
    (KSecurityNegotiationFailed.enabled() ? KTraceWrite(&KSecurityNegotiationFailed, traceId, inbound, error) : 0L)
#define TRACE_EID_DBG_CHECKPOINT_AI(ActivityId, Message, Function, Line, File) \
    (KEID_DBG_CHECKPOINT_AI.enabled() ? KTraceWrite(&KEID_DBG_CHECKPOINT_AI, ActivityId, Message, Function, Line, File) : 0L)
#define TRACE_EID_DBG_CHECKPOINT_WDATA_AI(ActivityId, Message, Status, D1, D2, D3, D4, Function, Line, File) \
    (KEID_DBG_CHECKPOINT_WDATA_AI.enabled() ? KTraceWrite(&KEID_DBG_CHECKPOINT_WDATA_AI, ActivityId, Message, Status, D1, D2, D3, D4, Function, Line, File) : 0L)
#define TRACE_EID_DBG_CHECKPOINT_WSTATUS_AI(ActivityId, Message, Status, Function, Line, File) \
    (KEID_DBG_CHECKPOINT_WSTATUS_AI.enabled() ? KTraceWrite(&KEID_DBG_CHECKPOINT_WSTATUS_AI, ActivityId, Message, Status, Function, Line, File) : 0L)
#define TRACE_EID_DBG_PRINTF_INFORMATIONAL(Value) \
    (KEID_DBG_PRINTF_INFORMATIONAL.enabled() ? KTraceWrite(&KEID_DBG_PRINTF_INFORMATIONAL, Value) : 0L)
#define TRACE_EID_DBG_CHECKPOINT_INFORMATIONAL(ActivityId, Message, Function, Line, File) \
    (KEID_DBG_CHECKPOINT_INFORMATIONAL.enabled() ? KTraceWrite(&KEID_DBG_CHECKPOINT_INFORMATIONAL, ActivityId, Message, Function, Line, File) : 0L)
#define TRACE_EID_DBG_CHECKPOINT_WDATA_INFORMATIONAL(ActivityId, Message, Status, D1, D2, D3, D4, Function, Line, File) \
    (KEID_DBG_CHECKPOINT_WDATA_INFORMATIONAL.enabled() ? KTraceWrite(&KEID_DBG_CHECKPOINT_WDATA_INFORMATIONAL, ActivityId, Message, Status, D1, D2, D3, D4, Function, Line, File) : 0L)
#define TRACE_EID_DBG_CHECKPOINT_WSTATUS_INFORMATIONAL(ActivityId, Message, Status, Function, Line, File) \
    (KEID_DBG_CHECKPOINT_WSTATUS_INFORMATIONAL.enabled() ? KTraceWrite(&KEID_DBG_CHECKPOINT_WSTATUS_INFORMATIONAL, ActivityId, Message, Status, Function, Line, File) : 0L)
#define TRACE_EID_ERR_OUT_OF_MEMORY(ActivityId, Status, ContextPointer, D1, D2, Function, Line, File) \
    (KEID_ERR_OUT_OF_MEMORY.enabled() ? KTraceWrite(&KEID_ERR_OUT_OF_MEMORY, ActivityId, Status, ContextPointer, D1, D2, Function, Line, File) : 0L)
#define TRACE_EID_FAILED_ASYNC_REQUEST(ActivityId, Status, ContextPointer, D1, D2, Function, Line, File) \
    (KEID_FAILED_ASYNC_REQUEST.enabled() ? KTraceWrite(&KEID_FAILED_ASYNC_REQUEST, ActivityId, Status, ContextPointer, D1, D2, Function, Line, File) : 0L)
#define TRACE_EID_TRACE_CANCEL_CALLED(ActivityId, ContextPointer, Cancelable, Completed, D1, Function, Line, File) \
    (KEID_TRACE_CANCEL_CALLED.enabled() ? KTraceWrite(&KEID_TRACE_CANCEL_CALLED, ActivityId, ContextPointer, Cancelable, Completed, D1, Function, Line, File) : 0L)
#define TRACE_EID_TRACE_CONFIG_CHANGE(ClassName, ContextPointer, ParameterName, OldValue, NewValue) \
    (KEID_TRACE_CONFIG_CHANGE.enabled() ? KTraceWrite(&KEID_TRACE_CONFIG_CHANGE, ClassName, ContextPointer, ParameterName, OldValue, NewValue) : 0L)
