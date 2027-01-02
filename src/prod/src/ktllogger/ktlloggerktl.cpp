// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;
#include "Common/BoundedString.h"

module opensf.ktllogger.initialization;
import std;
import opensf.ktl.trace;

using namespace KtlLogger;

KtlLoggerInitializationContext::KtlLoggerInitializationContext(ErrorCallback traceError)
    : traceError_(std::move(traceError))
{
}

ktl::StatusCode KtlLoggerInitializationContext::Create(
    KAllocator& allocator, std::uint32_t tag, ErrorCallback traceError, SPtr& context)
{
    if (!traceError) return ktl::status::invalid_parameter;
    SPtr created = new (tag, allocator) KtlLoggerInitializationContext(std::move(traceError));
    if (!created)
    {
        KTraceOutOfMemory(0, ktl::status::insufficient_resources, nullptr, tag, 0);
        return ktl::status::insufficient_resources;
    }
    if (!ktl::status::succeeded(created->Status())) return created->Status();
    context = std::move(created);
    return ktl::status::success;
}

void KtlLoggerInitializationContext::StartInitializeKtlLogger(
    KtlLogManager::MemoryThrottleLimits const& memory,
    KtlLogManager::AcceleratedFlushLimits const& flush,
    KtlLogManager::SharedLogContainerSettings const& sharedLog,
    wchar_t const* workDirectory, KAsyncContextBase* parent, CompletionCallback callback)
{
    stage_ = Stage::Directory;
    finalStatus_ = ktl::status::success;
    if (!Common::BoundedString(workDirectory, WorkDirectoryCapacity))
    {
        TraceFailure(workDirectory ? ktl::status::buffer_too_small : ktl::status::invalid_parameter);
        finalStatus_ = ktl::status::invalid_parameter;
    }
    else
    {
        memory_ = memory;
        flush_ = flush;
        sharedLog_ = sharedLog;
    }
    Start(parent, callback);
}

void KtlLoggerInitializationContext::OnStart()
{
    if (!ktl::status::succeeded(finalStatus_))
    {
        Complete(finalStatus_);
        return;
    }

    stage_ = Stage::Open;
    auto status = KtlLogManager::CreateInproc(GetThisAllocationTag(), GetThisAllocator(), manager_);
    if (ktl::status::succeeded(status))
    {
        status = manager_->StartOpenLogManager(this, {this, &KtlLoggerInitializationContext::OnManagerCompletion});
    }
    if (!ktl::status::succeeded(status))
    {
        TraceFailure(status);
        Complete(status);
    }
}

template<class Settings>
void KtlLoggerInitializationContext::Configure(
    Stage stage, KtlLogManager::ConfigureCode code, Settings const& settings)
{
    stage_ = stage;
    KBuffer::SPtr input;
    auto status = KBuffer::Create(sizeof(Settings), input, GetThisAllocator());
    if (!ktl::status::succeeded(status))
    {
        TraceFailure(status);
        Close(status);
        return;
    }

    // The shared-log record contains a non-trivial strong ID. Keep the typed
    // object alive until the asynchronous configure operation has finished.
    std::construct_at(static_cast<Settings*>(input->GetBuffer()), settings);
    CompletionCallback completed([this, input](KAsyncContextBase* parent, KAsyncContextBase& operation) {
        std::destroy_at(static_cast<Settings*>(input->GetBuffer()));
        OnConfigured(parent, operation);
    });
    configure_->StartConfigure(code, input.RawPtr(), result_, output_, this, completed);
}

void KtlLoggerInitializationContext::OnManagerCompletion(
    KAsyncContextBase*, KAsyncServiceBase&, ktl::StatusCode status)
{
    if (!ktl::status::succeeded(status)) TraceFailure(status);
    if (stage_ == Stage::Close)
    {
        // Once close was accepted, its callback is diagnostic only. SF reports
        // the configuration result even if asynchronous cleanup failed.
        Complete(finalStatus_);
        return;
    }
    if (!ktl::status::succeeded(status))
    {
        Complete(status);
        return;
    }

    status = manager_->CreateAsyncConfigureContext(configure_);
    if (!ktl::status::succeeded(status))
    {
        TraceFailure(status);
        Close(status);
        return;
    }
    KDbgCheckpointWDataInformational(0, "ConfigureMemoryThrottleLimits", status,
        memory_.WriteBufferMemoryPoolMax, memory_.WriteBufferMemoryPoolMin,
        memory_.WriteBufferMemoryPoolPerStream,
        100000000ULL * memory_.PeriodicFlushTimeInSec + memory_.PeriodicTimerIntervalInSec);
    Configure(Stage::Memory, KtlLogManager::ConfigureMemoryThrottleLimits3, memory_);
}

void KtlLoggerInitializationContext::OnConfigured(KAsyncContextBase*, KAsyncContextBase& operation)
{
    auto const status = operation.Status();
    if (!ktl::status::succeeded(status))
    {
        TraceFailure(status);
        Close(status);
        return;
    }
    if (stage_ == Stage::SharedLog)
    {
        Close(status);
        return;
    }

    configure_->Reuse();
    if (stage_ == Stage::Memory)
    {
        Configure(Stage::AcceleratedFlush, KtlLogManager::ConfigureAcceleratedFlushLimits, flush_);
        return;
    }

    auto const& id = sharedLog_.LogContainerId.Get();
    KDbgPrintfInformational("Configure shared log %ws LogId %08x-%04x-%04x-%02x%02x%02x%02x%02x%02x%02x%02x \n",
        sharedLog_.Path, id.Data1, id.Data2, id.Data3, id.Data4[0], id.Data4[1], id.Data4[2],
        id.Data4[3], id.Data4[4], id.Data4[5], id.Data4[6], id.Data4[7]);
    KDbgCheckpointWDataInformational(0, "ConfigureSharedLogSettings", status, id.Data1, sharedLog_.LogSize,
        100000000ULL * sharedLog_.MaximumNumberStreams + sharedLog_.MaximumRecordSize, 0);
    Configure(Stage::SharedLog, KtlLogManager::ConfigureSharedLogContainerSettings, sharedLog_);
}

void KtlLoggerInitializationContext::Close(ktl::StatusCode status)
{
    finalStatus_ = status;
    stage_ = Stage::Close;
    auto const closeStatus = manager_->StartCloseLogManager(this,
        {this, &KtlLoggerInitializationContext::OnManagerCompletion});
    if (!ktl::status::succeeded(closeStatus))
    {
        TraceFailure(closeStatus);
        Complete(closeStatus);
    }
}

void KtlLoggerInitializationContext::TraceFailure(ktl::StatusCode status, std::source_location location)
{
    KTraceFailedAsyncRequest(status, this, static_cast<std::uint32_t>(stage_), 0,
        location.function_name(), location.line(), location.file_name());
    traceError_(location.line(), stage_, status);
}

void KtlLoggerInitializationContext::OnCancel()
{
    KTraceCancelCalled(this, false, false, 0);
}

void KtlLoggerInitializationContext::OnCompleted()
{
    configure_.Reset();
    output_.Reset();
    manager_.Reset();
}
