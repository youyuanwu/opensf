/*++

    (c) 2010 by Microsoft Corp. All Rights Reserved.

    RvdLogManager.cpp

    Description:
      RvdLogManager implementation.

    History:
      PengLi        22-Oct-2010         Initial version.

--*/

module opensf.ktl.physical_log.internal;
import std;

//** RvdLogManager implementation
extern "C++" RvdLogManager::RvdLogManager() = default;
extern "C++" RvdLogManager::~RvdLogManager() = default;

extern "C++" ktl::StatusCode
RvdLogManager::Create(
    /* [in] */ std::uint32_t AllocationTag,
    /* [in] */ KAllocator& Allocator,
    /* [out] */ RvdLogManager::SPtr& Result)
{
    Result = new (AllocationTag, Allocator) RvdLogManagerImp(32);
    if (Result == nullptr)
    {
        return ktl::status::insufficient_resources;
    }

    ktl::StatusCode status = Result->Status();
    if (!ktl::status::succeeded(status))
    {
        Result.Reset();
    }

    return status;
}

//** RvdLogManagerImp Implementation
RvdLogManagerImp::RvdLogManagerImp(/* [in] */ std::uint32_t MaxNumberOfLogsHint)
    :   _ActivityCount(0),
        _IsActive(false)
{
    try { _OnDiskLogObjectArray.reserve(MaxNumberOfLogsHint); }
    catch (const std::bad_alloc&) { SetConstructorStatus(ktl::status::insufficient_resources); return; }
}

RvdLogManagerImp::~RvdLogManagerImp()
{
    ktl::Invariant(_ActivityCount == 0, "_ActivityCount == 0");
}

ktl::StatusCode
RvdLogManagerImp::Activate(
    /* [in][optional] */ KAsyncContextBase* const ParentAsyncContext,
    /* [in][optional] */ KAsyncContextBase::CompletionCallback CallbackPtr)
//
//  Description: This method starts an operation on an RvdLogManager instance. A RvdLogManager
//               acts as the "root" of a complete Log Service and hosts the all other objects
//               making up such a service. As long as the operation started by this method is
//               active, the corresponding Log Service instance is available - assuming no other
//               fault conditions. This active state is terminated via a call to Deactivate().
//               As with any KAsyncContext derivation, this will eventually cause the supplied
//               completion callback (CallbackPtr) to be invoked - optionally within a parent
//               KAsyncContext's dispatch apartment.
//
//  Parameters:  ParentAsyncContext - Optional parent KAsyncContext
//               CallbackPtr        - Optional completion (Deactivation complete) callback
//
//  Return:      STATUS_PENDING     - Service is operational
//
{
    ktl::DebugAssert([&] { return !_IsActive; });
    _IsActive = true;

    // A ref count representing that this instance is active; the API is "locked"
    // while _ActivityCount == 0  || !_IsActive. So this also unlocks the API.
    std::int32_t expected = 0;
    ktl::Invariant(_ActivityCount.compare_exchange_strong(expected, 1), "_ActivityCount.compare_exchange_strong(expected, 1)");

    Start(ParentAsyncContext, CallbackPtr);
    return ktl::status::pending;
}

void
RvdLogManagerImp::OnStart()
{
}

void
RvdLogManagerImp::Deactivate()
{
    ktl::DebugAssert([&] { return _IsActive.load(); });
    _IsActive = false;              // Lock the API

    Cancel();
}

void
RvdLogManagerImp::OnCancel()
{
    ktl::Invariant(!_IsActive, "!_IsActive");             // trap Cancel calls not from Deactivate()
    ReleaseActivity();              // Allow Eventual Complete() call
}

void
RvdLogManagerImp::DiskLogDestructed()
//
// Called by "child" RvdOnDiskLog as they destruct - they are no longer an "activity"
{
    ReleaseActivity();
}

ktl::StatusCode
RvdLogManagerImp::FindOrCreateLog(
    /* [in] */ bool const MustCreate,
    /* [in] */ KGuid& DiskId,
    /* [in] */ RvdLogId& LogId,
    /* [in] */ std::wstring_view OptionalLoggerPath,
    /* [out] */ KSharedPtr<RvdOnDiskLog>& ResultRvdLog)
//
//  Common logic for maintaining _OnDiskLogObjectArray for log open, create, and delete Async Contexts
//
//  Returns:
//      STATUS_SUCCESS:                 A ref counted RvdOnDiskLog* is returned via ResultRvdLog
//      STATUS_INSUFFICIENT_RESOURCES:  RvdOnDiskLog could not be allocated - out of memory
//      STATUS_OBJECT_NAME_COLLISION:   Attempt to Create an existing log
//
{
    ktl::DebugAssert([&] { return _ActivityCount > 0; });
    ResultRvdLog.Reset();

    KGuid               diskId;
    RvdLogId            logId;
    RvdOnDiskLog::SPtr  logObject;
    std::wstring        fullyQualifiedLogName;
    ktl::StatusCode            status;

    status = OptionalLoggerPath.empty()
        ? RvdDiskLogConstants::BuildFullyQualifiedLogName(DiskId, LogId, fullyQualifiedLogName)
        : ktl::log::copy_path(OptionalLoggerPath, fullyQualifiedLogName);
    if (!ktl::status::succeeded(status))
    {
        return status;
    }

    std::lock_guard lock(_Lock);
    {
        // Try to find an existing log object.
        std::int32_t lastFreeElement = -1;
        for (std::uint32_t index = 0; index < _OnDiskLogObjectArray.size(); index++)
        {
            if (_OnDiskLogObjectArray[index].WRef)
            {
                // Have WeakRef::SPtr @ _OnDiskLogObjectArray[index].WRef for potentially matching LogId
                logObject = _OnDiskLogObjectArray[index].WRef->TryGetTarget();
                if (logObject)
                {
                    // Have logObject
                    logObject->QueryLogId(diskId, logId);
                    if ((diskId == DiskId) && (logId == LogId))
                    {
                        // At this point we have found an existing RvdOnDiskLog matching the requested log.
                        // And we own a reference on that instance - meaning it will not go away so we may leave
                        // this lock block.
                        break;
                    }
                    else
                    {

                        logObject.Reset();      // May cause destruction
                    }
                }
                else
                {
                    // Found a stranded weak ref - free it
                    _OnDiskLogObjectArray[index].WRef.Reset();
                    lastFreeElement = index;
                }
            }
            else
            {
                lastFreeElement = index;
            }
        }

        if (!logObject)
        {
            // BUG, richhas, xxxxx, limit the number of total logs to be <= MaxNumberOfDisksPerNode*MaxNumberOfLogsPerDisk

            // Create new log object
            logObject = new (KTL_TAG_LOGGER, GetThisAllocator()) RvdOnDiskLog(this, DiskId, LogId, std::move(fullyQualifiedLogName));
            if (!logObject)
            {
                return ktl::status::insufficient_resources;
            }

            // Account for the created RvdOnDiskLog instance. Beyond this point DiskLogDestructed()
            // will be called for the ctor'd RvdOnDiskLog; which in turn calls ReleaseActivity() which
            // closes this call to TryAcquireActivity().
            ktl::Invariant(TryAcquireActivity(), "TryAcquireActivity()");

            ktl::StatusCode status1 = logObject->Status();
            if (!ktl::status::succeeded(status1))
            {
                logObject.Reset();          // dtor called
                return status1;
            }

            // Store weak ref sptr in the array
            DiskLogWRef newDiskLogWRef = logObject->GetWeakRef();
            if (lastFreeElement != -1)
            {
                // Reuse an empty array slot
                ktl::DebugAssert([&] { return !_OnDiskLogObjectArray[lastFreeElement].WRef; });
                _OnDiskLogObjectArray[lastFreeElement].WRef = std::move(newDiskLogWRef);
                _OnDiskLogObjectArray[lastFreeElement].Key = LogId;
            }
            else
            {
                try { _OnDiskLogObjectArray.push_back({LogId, std::move(newDiskLogWRef)}); }
                catch (const std::bad_alloc&) { return ktl::status::insufficient_resources; }
            }
        }
        else if (MustCreate)
        {
            return ktl::status::object_name_collision;
        }
    }

    ResultRvdLog = std::move(logObject);
    return ktl::status::success;
}

//** RegisterVerificationCallback
ktl::StatusCode
RvdLogManagerImp::RegisterVerificationCallback(
    /* [in] */ const RvdLogStreamType& LogStreamType,
    /* [in] */ VerificationCallback Callback)
{
    try
    {
        auto inserted = _callbacks.insert_or_assign(LogStreamType.Get(), std::move(Callback)).second;
        return inserted ? ktl::status::success : ktl::status::object_name_exists;
    }
    catch (std::bad_alloc const&) { return ktl::status::insufficient_resources; }
}

//** UnRegisterVerificationCallback
RvdLogManager::VerificationCallback
RvdLogManagerImp::UnRegisterVerificationCallback(/* [in] */ const RvdLogStreamType& LogStreamType)
{
    auto entry = _callbacks.extract(LogStreamType.Get());
    return entry ? std::move(entry.mapped()) : VerificationCallback{};
}

//** QueryVerificationCallback
RvdLogManager::VerificationCallback
RvdLogManagerImp::QueryVerificationCallback(/* [in] */ const RvdLogStreamType& LogStreamType)
{
    auto found = _callbacks.find(LogStreamType.Get());
    return found == _callbacks.end() ? VerificationCallback{} : found->second;
}
