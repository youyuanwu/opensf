#pragma once

#include "data/utilities/StatusConverter.h"

#define LR_TRACE_EXCEPTIONINFORECORD(text, rec, status) \
    EventSource::Events->ExceptionInfo( \
        TracePartitionId, \
        ReplicaId, \
        text, \
        rec.RecordType, \
        rec.Lsn, \
        rec.Psn, \
        status); \

#define LR_TRACE_EXCEPTIONINFO(text, status) \
    EventSource::Events->ExceptionInfo( \
        TracePartitionId, \
        ReplicaId, \
        text, \
        Data::LogRecordLib::LogRecordType::Enum::Invalid, \
        -1, \
        -1, \
        status); \

#define LR_TRACE_EXCEPTION_STATUS(text, status) \
    EventSource::Events->Exception( \
        TracePartitionId, \
        ReplicaId, \
        text, \
        Data::LogRecordLib::LogRecordType::Enum::Invalid, \
        -1, \
        -1, \
        status); \

#define LR_TRACE_EXCEPTION(text, status) \
    if (status == Data::Utilities::StatusConverter::ObjectClosed) \
    { \
        LR_TRACE_EXCEPTIONINFO(text, status) \
    } \
    else \
    { \
        EventSource::Events->Exception( \
            TracePartitionId, \
            ReplicaId, \
            text, \
            Data::LogRecordLib::LogRecordType::Enum::Invalid, \
            -1, \
            -1, \
            status); \
    } \

#define LR_TRACE_EXCEPTIONRECORD(text, rec, status) \
    if (status == Data::Utilities::StatusConverter::ObjectClosed) \
    { \
        LR_TRACE_EXCEPTIONINFORECORD(text, rec, status) \
    } \
    else \
    { \
        EventSource::Events->Exception( \
            TracePartitionId, \
            ReplicaId, \
            text, \
            rec.RecordType, \
            rec.Lsn, \
            rec.Psn, \
            status); \
    } \

#define LR_TRACE_UNEXPECTEDEXCEPTION_STATUS(text, status) \
    EventSource::Events->ExceptionError( \
        TracePartitionId, \
        ReplicaId, \
        text, \
        Data::LogRecordLib::LogRecordType::Enum::Invalid, \
        -1, \
        -1, \
        status); \

#define LR_TRACE_UNEXPECTEDEXCEPTION(text, status) \
    EventSource::Events->ExceptionError( \
        TracePartitionId, \
        ReplicaId, \
        text, \
        Data::LogRecordLib::LogRecordType::Enum::Invalid, \
        -1, \
        -1, \
        status); \

#define LR_TRACE_UNEXPECTEDEXCEPTIONRECORD(text, rec, status) \
    EventSource::Events->ExceptionError( \
        TracePartitionId, \
        ReplicaId, \
        text, \
        rec.RecordType, \
        rec.Lsn, \
        rec.Psn, \
        status); \

#define FIRST_NTSTATUS_ERROR(status1, status2) ktl::status::succeeded(status1) ? status2 : status1

#define BM_TRACE_AND_CO_RETURN_ON_FAILURE(text, id, statusValue) \
    if (!ktl::status::succeeded(statusValue)) \
    { \
        EventSource::Events->IBM_BackupAsyncFinishError( \
            TracePartitionId, \
            ReplicaId, \
            id, \
            L"status", \
            statusValue, \
            text); \
        co_return statusValue; \
    } \

#define BM_TRACE_AND_CO_RETURN(text, id, status) \
    EventSource::Events->IBM_BackupAsyncFinishError( \
        TracePartitionId, \
        ReplicaId, \
        id, \
        L"status", \
        status, \
        text); \
    co_return status;
