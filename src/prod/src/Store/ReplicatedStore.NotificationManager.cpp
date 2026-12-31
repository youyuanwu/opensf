// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/DateTimeInterop.h"
#include "ReplicatedStoreTypes.h"
#include "Common/Global.h"
#include "Common/ReaderQueue.h"
#include "Common/StringUtility.h"
#include "api/definitions/IKeyValueStoreItemMetadataResult.h"
#include "api/definitions/IKeyValueStoreItemResult.h"
#include "api/definitions/ISecondaryEventHandler.h"
#include "api/definitions/IStoreEnumerator.h"
#include "api/definitions/IStoreItemMetadata.h"
#include "api/definitions/IStoreItem.h"
#include "api/definitions/IStoreItemMetadataEnumerator.h"
#include "api/definitions/IStoreItemEnumerator.h"
#include "api/definitions/IStoreNotificationEnumerator.h"
#include "Constants.h"
#include "CounterTypes.h"
#include "KeyValueStoreItemMetadataResult.h"
#include "KeyValueStoreItemResult.h"
#include "ReplicatedStoreEnumeratorBase.h"
#include "ReplicationOperationType.h"
#include "ReplicationOperation.h"
#include "ReplicatedStore.NotificationManager.h"

import std;
import opensf.common.tracing;
import opensf.store.events;

using namespace Common;

using namespace Store;

StringLiteral const TraceComponent("NotificationManager");

// *************
// Inner Classes
// *************

class ReplicatedStore::NotificationManager::StoreItemMetadata 
    : public ComponentRoot
    , public Api::IStoreItemMetadata
{
public:
    StoreItemMetadata(
        std::int64_t lsn,
        std::wstring && type,
        std::wstring && key,
        DateTime fileTime,
        DateTime fileTimeOnPrimary,
        std::size_t valueSize)
        : lsn_(lsn)
        , type_(std::forward<std::wstring>(type))
        , key_(std::forward<std::wstring>(key))
        , fileTime_(fileTime)
        , fileTimeOnPrimary_(fileTimeOnPrimary)
        , valueSize_(valueSize)
    {
    }

    std::int64_t GetOperationLSN() const { return lsn_; }
    std::wstring const & GetType() const { return type_; }
    std::wstring const & GetKey() const { return key_; }
    DateTime GetLastModifiedUtc() const { return fileTime_; }
    DateTime GetLastModifiedOnPrimaryUtc() const { return fileTimeOnPrimary_; }
    std::size_t GetValueSize() const { return valueSize_; }

    std::wstring TakeType() { return std::move(type_); }
    std::wstring TakeKey() { return std::move(key_); }

    Api::IKeyValueStoreItemMetadataResultPtr ToKeyValueItemMetadata()
    {
        auto sPtr = std::make_shared<KeyValueStoreItemMetadataResult>(
            key_,
            static_cast<Common::Win32Long>(valueSize_),
            lsn_,
            Common::DateTimeInterop::ToFileTime(fileTime_),
            Common::DateTimeInterop::ToFileTime(fileTimeOnPrimary_));
        return Api::IKeyValueStoreItemMetadataResultPtr(sPtr.get(), sPtr->CreateComponentRoot());
    }

private:
    std::int64_t lsn_;
    std::wstring type_;
    std::wstring key_;
    DateTime fileTime_;
    DateTime fileTimeOnPrimary_;
    std::size_t valueSize_;
};

class ReplicatedStore::NotificationManager::StoreItem 
    : public ComponentRoot
    , public Api::IStoreItem
{
public:
    StoreItem(
        std::int64_t lsn,
        std::wstring && type,
        std::wstring && key,
        DateTime fileTime,
        DateTime fileTimeOnPrimary,
        std::vector<std::byte> && value,
        bool isDelete)
        : metadata_(std::make_shared<StoreItemMetadata>(
            lsn,
            std::forward<std::wstring>(type),
            std::forward<std::wstring>(key),
            fileTime,
            fileTimeOnPrimary,
            value.size()))
        , value_(std::forward<std::vector<std::byte>>(value))
        , isDelete_(isDelete)
    {
    }

    StoreItem(
        std::shared_ptr<StoreItemMetadata> const & metadata,
        std::vector<std::byte> && value,
        bool isDelete)
        : metadata_(metadata)
        , value_(std::forward<std::vector<std::byte>>(value))
        , isDelete_(isDelete)
    {
    }

    std::shared_ptr<StoreItemMetadata> const & GetMetadata() const { return metadata_; }

    std::int64_t GetOperationLSN() const { return metadata_->GetOperationLSN(); }
    std::wstring const & GetType() const { return metadata_->GetType(); }
    std::wstring const & GetKey() const { return metadata_->GetKey(); }
    DateTime GetLastModifiedUtc() const { return metadata_->GetLastModifiedUtc(); }
    DateTime GetLastModifiedOnPrimaryUtc() const { return metadata_->GetLastModifiedOnPrimaryUtc(); }
    std::size_t GetValueSize() const { return metadata_->GetValueSize(); }
    std::vector<std::byte> const & GetValue() const { return value_; }

    std::wstring TakeType() { return metadata_->TakeType(); }
    std::wstring TakeKey() { return metadata_->TakeKey(); }
    std::vector<std::byte> TakeValue() { return std::move(value_); }

    bool IsDelete() const { return isDelete_; }

    Api::IKeyValueStoreItemMetadataResultPtr ToKeyValueItemMetadata()
    {
        return metadata_->ToKeyValueItemMetadata();
    }

    Api::IKeyValueStoreItemResultPtr ToKeyValueItem()
    {
        auto sPtr = std::make_shared<KeyValueStoreItemResult>(
            this->GetKey(),
            std::move(value_),
            this->GetOperationLSN(),
            Common::DateTimeInterop::ToFileTime(this->GetLastModifiedUtc()),
            Common::DateTimeInterop::ToFileTime(this->GetLastModifiedOnPrimaryUtc()));
        return Api::IKeyValueStoreItemResultPtr(sPtr.get(), sPtr->CreateComponentRoot());
    }

private:
    std::shared_ptr<StoreItemMetadata> metadata_;
    std::vector<std::byte> value_;
    bool isDelete_;
};

class ReplicatedStore::NotificationManager::IScopedEnumerator : public ComponentRoot
{
public:
    virtual bool IsStoreActive() const = 0;
    virtual bool IsEnumeratorClosed() const = 0;
};

class ReplicatedStore::NotificationManager::StoreItemMetadataEnumerator 
    : public ReplicatedStoreEnumeratorBase
    , public Api::IStoreItemMetadataEnumerator
{
public:
    StoreItemMetadataEnumerator(
        ReplicatedStore::NotificationManager::IScopedEnumerator const & owner,
        std::wstring const & keyPrefix,
        bool strictPrefix,
        EnumerationSPtr const & enumSPtr)
        : ReplicatedStoreEnumeratorBase()
        , owner_(owner)
        , keyPrefix_(keyPrefix)
        , strictPrefix_(strictPrefix)
        , enumSPtr_(enumSPtr)
        , root_(owner.CreateComponentRoot())
        , metadata_()
        , metadataLock_()
        , currentProgress_(0)
    {
    }

    virtual ErrorCode MoveNext() override
    {
        return this->OnMoveNextBase();
    }

    virtual ErrorCode OnMoveNextBase() override
    {
        // Unblock replicated store close if the notification is taking a long
        // time to process.
        //
        if (!owner_.IsStoreActive())
        {
            WriteInfo(
                TraceComponent,
                "{0} replicated store closed - aborting copy notification",
                this->TraceId);

            return ErrorCodeValue::ObjectClosed;
        }

        AcquireWriteLock lock(metadataLock_);

        if (owner_.IsEnumeratorClosed())
        {
            WriteError(
                TraceComponent,
                "{0} IStoreEnumerator cannot be used outside notification context",
                this->TraceId);

            metadata_.reset();
            return ErrorCodeValue::InvalidState;
        }

        auto error = enumSPtr_->MoveNext();
        if (!error.IsSuccess()) 
        { 
            metadata_.reset();
            return error; 
        }

        std::int64_t lsn = 0;
        error = enumSPtr_->CurrentOperationLSN(lsn);
        if (!error.IsSuccess()) 
        { 
            metadata_.reset();
            return error; 
        }

        std::wstring type;
        error = enumSPtr_->CurrentType(type);
        if (!error.IsSuccess()) 
        { 
            metadata_.reset();
            return error; 
        }

        std::wstring key;
        error = enumSPtr_->CurrentKey(key);
        if (!error.IsSuccess()) 
        { 
            metadata_.reset();
            return error; 
        }

        if (strictPrefix_ && !StringUtility::StartsWith(key, keyPrefix_))
        {
            metadata_.reset();
            return ErrorCodeValue::EnumerationCompleted;
        }

        FILETIME fileTime;
        error = enumSPtr_->CurrentLastModifiedFILETIME(fileTime);
        if (!error.IsSuccess()) 
        { 
            metadata_.reset();
            return error; 
        }

        FILETIME fileTimeOnPrimary;
        error = enumSPtr_->CurrentLastModifiedOnPrimaryFILETIME(fileTimeOnPrimary);
        if (!error.IsSuccess())
        {
            metadata_.reset();
            return error;
        }
        
        std::size_t valueSize;
        error = enumSPtr_->CurrentValueSize(valueSize);
        if (!error.IsSuccess()) 
        { 
            metadata_.reset();
            return error; 
        }

        metadata_ = std::make_shared<StoreItemMetadata>(
            lsn,
            std::move(type),
            std::move(key),
            Common::DateTimeInterop::FromFileTime(fileTime),
            Common::DateTimeInterop::FromFileTime(fileTimeOnPrimary),
            valueSize);

        ++currentProgress_;

        return error;
    }

    virtual ErrorCode TryMoveNext(bool & success) override
    {
        return this->TryMoveNextBase(success);
    }

    virtual Api::IStoreItemMetadataPtr GetCurrentItemMetadata() override
    {
        AcquireReadLock lock(metadataLock_);

        return Api::IStoreItemMetadataPtr(metadata_.get(), metadata_->CreateComponentRoot());
    }

    void GetQueryStatus(
        /* [out] */ std::wstring & prefix,
        /* [out] */ std::size_t & progress)
    {
        AcquireReadLock lock(metadataLock_);

        prefix = keyPrefix_;
        progress = currentProgress_;
    }

private:
    IScopedEnumerator const & owner_;
    std::wstring keyPrefix_;
    bool strictPrefix_;
    ComponentRootSPtr root_;
    RwLock metadataLock_;
    std::size_t currentProgress_;

protected:
    // destruct enumeration before root, which holds the associated transaction
    EnumerationSPtr enumSPtr_;
    std::shared_ptr<StoreItemMetadata> metadata_;
};

class ReplicatedStore::NotificationManager::StoreItemEnumerator 
    : public StoreItemMetadataEnumerator
    , public Api::IStoreItemEnumerator
{
public:
    StoreItemEnumerator(
        /* [in] */ ReplicatedStore::NotificationManager::IScopedEnumerator const & owner,
        std::wstring const & keyPrefix,
        bool strictPrefix,
        EnumerationSPtr const & enumSPtr)
        : StoreItemMetadataEnumerator(
            owner,
            keyPrefix,
            strictPrefix,
            enumSPtr)
        , item_()
        , itemLock_()
    {
    }

    ErrorCode MoveNext() override
    {
        return this->OnMoveNextBase();
    }

    ErrorCode OnMoveNextBase() override
    {
        AcquireWriteLock lock(itemLock_);

        auto error = StoreItemMetadataEnumerator::OnMoveNextBase();
        if (!error.IsSuccess())
        {
            metadata_.reset();
            item_.reset();
            return error;
        }

        std::vector<std::byte> value;
        error = enumSPtr_->CurrentValue(value);
        if (!error.IsSuccess()) 
        { 
            metadata_.reset();
            item_.reset();
            return error; 
        }

        item_ = std::make_shared<StoreItem>(
            metadata_,  // GetCurrentItemMetadata() should still work
            std::move(value),
            false);     // isDelete

        return error;
    }

    ErrorCode TryMoveNext(bool & success) override
    {
        return this->TryMoveNextBase(success);
    }

    Api::IStoreItemMetadataPtr GetCurrentItemMetadata() override
    {
        AcquireReadLock lock(itemLock_);

        return StoreItemMetadataEnumerator::GetCurrentItemMetadata();
    }

    Api::IStoreItemPtr GetCurrentItem() override
    {
        AcquireReadLock lock(itemLock_);

        return Api::IStoreItemPtr(item_.get(), item_->CreateComponentRoot());
    }

private:
    std::shared_ptr<StoreItem> item_;
    RwLock itemLock_;
};

class ReplicatedStore::NotificationManager::StoreItemListEnumerator 
    : public ReplicatedStoreEnumeratorBase
    , public Api::IStoreNotificationEnumerator
{
public:
    StoreItemListEnumerator(
        std::vector<std::shared_ptr<StoreItem>> && items)
        : ReplicatedStoreEnumeratorBase()
        , items_(std::move(items))
        , itemLock_()
        , currentIndex_(0)
    {
    }

    std::size_t GetItemsSize() const
    {
        return items_.size();
    }

    std::int64_t GetOperationLSN() const
    {
        if (!items_.empty())
        {
            return items_.front()->GetOperationLSN();
        }

        return 0;
    }

    ErrorCode MoveNext() override
    {
        return this->OnMoveNextBase();
    }

    ErrorCode OnMoveNextBase() override
    {
        AcquireWriteLock lock(itemLock_);

        if (currentIndex_ < std::numeric_limits<std::size_t>::max() &&
            ++currentIndex_ <= items_.size())
        {
            return ErrorCodeValue::Success;
        }
        else
        {
            return ErrorCodeValue::EnumerationCompleted;
        }
    }

    ErrorCode TryMoveNext(bool & success) override
    {
        return this->TryMoveNextBase(success);
    }

    void Reset()
    {
        AcquireWriteLock lock(itemLock_);

        currentIndex_ = 0;
    }

    Api::IStoreItemMetadataPtr GetCurrentItemMetadata()
    {
        AcquireReadLock lock(itemLock_);

        if (currentIndex_ > 0 && currentIndex_ <= items_.size())
        {
            std::shared_ptr<StoreItemMetadata> const & sPtr = items_[currentIndex_-1]->GetMetadata();
            return Api::IStoreItemMetadataPtr(sPtr.get(), sPtr->CreateComponentRoot());
        }

        return Api::IStoreItemMetadataPtr();
    }

    Api::IStoreItemPtr GetCurrentItem()
    {
        AcquireReadLock lock(itemLock_);

        if (currentIndex_ > 0 && currentIndex_ <= items_.size())
        {
            std::shared_ptr<StoreItem> const & sPtr = items_[currentIndex_-1];
            return Api::IStoreItemPtr(sPtr.get(), sPtr->CreateComponentRoot());
        }

        return Api::IStoreItemPtr();
    }

private:
    std::vector<std::shared_ptr<StoreItem>> items_;
    RwLock itemLock_;
    std::size_t currentIndex_;
};

class ReplicatedStore::NotificationManager::StoreEnumerator 
    : public IScopedEnumerator
    , public Api::IStoreEnumerator
{
public:
    StoreEnumerator(
        /* [in] */ ReplicatedStore::NotificationManager & owner,
        TransactionSPtr && txSPtr,
        ComponentRoot const & root)
        : owner_(owner)
        , txSPtr_(std::move(txSPtr))
        , root_(root.CreateComponentRoot())
        , lock_()
        , isClosed_(false)
    {
    }

    bool IsStoreActive() const
    {
        return owner_.replicatedStore_.IsActive;
    }

    bool IsEnumeratorClosed() const
    {
        AcquireReadLock lock(lock_);
        return isClosed_;
    }

    void Close()
    {
        AcquireWriteLock lock(lock_);
        isClosed_ = true;
        txSPtr_.reset();
    }

    ErrorCode GetTransaction(/* [out] */ TransactionSPtr & txSPtr)
    {
        AcquireReadLock lock(lock_);

        if (isClosed_)
        {
            // Do not return ObjectClosed, which indicates the replica is closed.
            // Here the enumerator is being used outside its intended lifetime.
            //
            WriteError(
                TraceComponent,
                "{0} IStoreEnumerator cannot be used outside notification context",
                this->TraceId);
            return ErrorCodeValue::InvalidState;
        }

        txSPtr = txSPtr_;

        return ErrorCodeValue::Success;
    }

    ErrorCode Enumerate(
        std::wstring const & type,
        std::wstring const & keyPrefix,
        bool strictPrefix,
        /* [out] */ Api::IStoreItemEnumeratorPtr & itemEnumerator)
    {
        TransactionSPtr txSPtr;
        auto error = this->GetTransaction(txSPtr);
        if (!error.IsSuccess()) { return error; }

        EnumerationSPtr enumSPtr;
        error = owner_.CreateEnumeration(txSPtr, type, keyPrefix, enumSPtr);
        if (!error.IsSuccess()) { return error; }

        auto sPtr = std::make_shared<StoreItemEnumerator>(*this, keyPrefix, strictPrefix, enumSPtr);
        itemEnumerator = Api::IStoreItemEnumeratorPtr(sPtr.get(), sPtr->CreateComponentRoot());

        {
            AcquireWriteLock lock(lock_);

            currentEnumeratorPtr_ = sPtr;
        }

        return ErrorCodeValue::Success;
    }

    ErrorCode EnumerateMetadata(
        std::wstring const & type,
        std::wstring const & keyPrefix,
        bool strictPrefix,
        /* [out] */ Api::IStoreItemMetadataEnumeratorPtr & itemMetadataEnumerator)
    {
        TransactionSPtr txSPtr;
        auto error = this->GetTransaction(txSPtr);
        if (!error.IsSuccess()) { return error; }

        EnumerationSPtr enumSPtr;
        error = owner_.CreateEnumeration(txSPtr, type, keyPrefix, enumSPtr);
        if (!error.IsSuccess()) { return error; }

        auto sPtr = std::make_shared<StoreItemMetadataEnumerator>(*this, keyPrefix, strictPrefix, enumSPtr);
        itemMetadataEnumerator = Api::IStoreItemMetadataEnumeratorPtr(sPtr.get(), sPtr->CreateComponentRoot());

        {
            AcquireWriteLock lock(lock_);

            currentEnumeratorPtr_ = sPtr;
        }

        return ErrorCodeValue::Success;
    }

    ErrorCode EnumerateKeyValueStore(
        std::wstring const & keyPrefix,
        bool strictPrefix,
        /* [out] */ Api::IStoreItemEnumeratorPtr & itemEnumerator)
    {
        return this->Enumerate(*Constants::KeyValueStoreItemType, keyPrefix, strictPrefix, itemEnumerator);
    }

    ErrorCode EnumerateKeyValueStoreMetadata(
        std::wstring const & keyPrefix,
        bool strictPrefix,
        /* [out] */ Api::IStoreItemMetadataEnumeratorPtr & itemMetadataEnumerator)
    {
        return this->EnumerateMetadata(*Constants::KeyValueStoreItemType, keyPrefix, strictPrefix, itemMetadataEnumerator);
    }

    void GetQueryStatus(
        /* [out] */ std::shared_ptr<std::wstring> & copyNotificationPrefix,
        /* [out] */ std::size_t & copyNotificationProgress)
    {
        std::shared_ptr<StoreItemMetadataEnumerator> enumeratorSPtr;
        {
            AcquireReadLock lock(lock_);

            enumeratorSPtr = currentEnumeratorPtr_;
        }

        if (enumeratorSPtr)
        {
            std::wstring prefix;
            enumeratorSPtr->GetQueryStatus(prefix, copyNotificationProgress);
            copyNotificationPrefix = std::make_shared<std::wstring>(prefix);
        }
    }

private:
    ReplicatedStore::NotificationManager & owner_;
    TransactionSPtr txSPtr_;
    ComponentRootSPtr root_;
    mutable RwLock lock_;
    bool isClosed_;
    std::shared_ptr<StoreItemMetadataEnumerator> currentEnumeratorPtr_;
};

// *******************
// NotificationManager
// *******************

ReplicatedStore::NotificationManager::NotificationManager(
    /* [in] */ ReplicatedStore & owner,
    Api::ISecondaryEventHandlerPtr const & secondaryEventHandler,
    SecondaryNotificationMode::Enum notificationMode)
    : PartitionedReplicaTraceComponent(owner) 
    , replicatedStore_(owner)
    , secondaryEventHandler_(secondaryEventHandler)
    , notificationMode_(notificationMode)
    , notificationBuffer_()
    , notificationBufferLock_()
    , dispatchQueueSPtr_()
    , dispatchDrainedEvent_(false)
    , dispatchError_()
{
    if (SecondaryNotificationMode::ToPublicApi(notificationMode_) == FABRIC_KEY_VALUE_STORE_NOTIFICATION_MODE_INVALID)
    {
        WriteInfo(
            TraceComponent,
            "{0} invalid notification mode {1}",
            this->TraceId,
            notificationMode_);

        notificationMode_ = SecondaryNotificationMode::None;
    }

    if (this->IsEnabled())
    {
        WriteInfo(
            TraceComponent,
            "{0} secondary notifications enabled: {1}",
            this->TraceId,
            notificationMode_);
    }
    else
    {
        WriteInfo(
            TraceComponent,
            "{0} secondary notifications disabled",
            this->TraceId);
    }
}

bool ReplicatedStore::NotificationManager::IsEnabled() const
{
    return (notificationMode_ != SecondaryNotificationMode::None && secondaryEventHandler_.get() != NULL);
}

bool ReplicatedStore::NotificationManager::IsNonBlockingQuorumAcked() const
{
    return (notificationMode_ == SecondaryNotificationMode::NonBlockingQuorumAcked && secondaryEventHandler_.get() != NULL);
}

ErrorCode ReplicatedStore::NotificationManager::CreateEnumeration(
    TransactionSPtr const & txSPtr,
    std::wstring const & type,
    std::wstring const & keyPrefix,
    /* [out] */ EnumerationSPtr & enumSPtr)
{
    return replicatedStore_.LocalStore->CreateEnumerationByTypeAndKey(
        txSPtr,
        type,
        keyPrefix,
        enumSPtr);
}

ErrorCode ReplicatedStore::NotificationManager::NotifyCopyComplete()
{
    if (!this->IsEnabled())
    {
        return ErrorCodeValue::Success;
    }

    TransactionSPtr txSPtr;
    auto error = replicatedStore_.CreateLocalStoreTransaction(txSPtr);

    if (!error.IsSuccess()) { return error; }

    Api::IStoreEnumeratorPtr ptr;
    {
        AcquireWriteLock lock(currentStoreEnumeratorLock_);

        auto sPtr = std::make_shared<StoreEnumerator>(*this, std::move(txSPtr), replicatedStore_.Root);
        ptr = Api::IStoreEnumeratorPtr(sPtr.get(), sPtr->CreateComponentRoot()); 
        currentStoreEnumeratorSPtr_ = std::move(sPtr);
    }

    WriteInfo(
        TraceComponent,
        "{0} notifying copy completion",
        this->TraceId);

    dispatchError_ = secondaryEventHandler_->OnCopyComplete(ptr);

    {
        AcquireWriteLock lock(currentStoreEnumeratorLock_);

        currentStoreEnumeratorSPtr_->Close();
        currentStoreEnumeratorSPtr_.reset();
    }

    if (dispatchError_.IsSuccess())
    {
        WriteInfo(
            TraceComponent, 
            "{0} OnCopyComplete() succeeded",
            this->TraceId);
    }
    else
    {
        WriteWarning(
            TraceComponent, 
            "{0} OnCopyComplete() returned error {1}: details='{2}'", 
            this->TraceId, 
            dispatchError_,
            dispatchError_.Message);
    }

    error = replicatedStore_.PostCopyNotification();
    
    if (!error.IsSuccess())
    {
        WriteWarning(
            TraceComponent, 
            "{0} Best-effort PostCopyNotification() failed: error {1}",
            this->TraceId, 
            error);
    }

    return dispatchError_;
}

ErrorCode ReplicatedStore::NotificationManager::NotifyReplication(
    std::vector<ReplicationOperation> const & replicationOperation,
    ::FABRIC_SEQUENCE_NUMBER operationLsn,
    ::FABRIC_SEQUENCE_NUMBER lastQuorumAcked)
{
    if (!this->IsEnabled())
    {
        return ErrorCodeValue::Success;
    }

    if (!dispatchError_.IsSuccess())
    {
        return dispatchError_;
    }

    std::vector<std::shared_ptr<StoreItem>> items;
    for (auto it = replicationOperation.begin(); it != replicationOperation.end(); ++it)
    {
        bool isDelete = (it->Operation == ReplicationOperationType::Delete);

        auto sPtr = std::make_shared<StoreItem>(
            operationLsn,
            std::wstring(it->Type),
            std::wstring(it->Key),
            DateTime::Now(),
            it->GetLastModifiedOnPrimaryUtcAsDateTime(),
            std::vector<std::byte>(it->Bytes),
            isDelete);

        items.push_back(std::move(sPtr));
    }

    auto sPtr = std::make_shared<StoreItemListEnumerator>(std::move(items));

    if (notificationMode_ == SecondaryNotificationMode::BlockSecondaryAck)
    {
        this->Dispatch(sPtr);
    }
    else if (notificationMode_ == SecondaryNotificationMode::NonBlockingQuorumAcked)
    {
        if (!dispatchQueueSPtr_)
        {
            TRACE_ERROR_AND_TESTASSERT(TraceComponent, "{0} dispatching not started", this->TraceId);

            return ErrorCodeValue::InvalidState;
        }

        bool scheduleDispatch = false;
        {
            AcquireExclusiveLock lock(notificationBufferLock_);

            while (!notificationBuffer_.empty() && notificationBuffer_.front()->GetOperationLSN() <= lastQuorumAcked)
            {
                auto item = notificationBuffer_.front();

                scheduleDispatch = dispatchQueueSPtr_->EnqueueWithoutDispatch(std::make_unique<StoreItemListEnumeratorSPtr>(std::move(item)));

                notificationBuffer_.pop();
            }

            notificationBuffer_.push(std::move(sPtr));
        }

        if (scheduleDispatch)
        {
            auto root = replicatedStore_.Root.CreateComponentRoot();
            Threadpool::Post([this, root]() { dispatchQueueSPtr_->Dispatch(); });
        }
    }
    else
    {
        TRACE_ERROR_AND_TESTASSERT(TraceComponent, "{0} invalid notification mode {1}", this->TraceId, notificationMode_);

        return ErrorCodeValue::InvalidState;
    }

    return dispatchError_;
}

void ReplicatedStore::NotificationManager::ScheduleDispatchPump()
{
    auto root = replicatedStore_.Root.CreateComponentRoot();
    Threadpool::Post([this, root]() { this->DispatchPump(); });
}

void ReplicatedStore::NotificationManager::DispatchPump()
{
    bool shouldPump = false;
    do
    {
        auto operation = dispatchQueueSPtr_->BeginDequeue(
            TimeSpan::MaxValue,
            [this](AsyncOperationSPtr const & operation) { this->OnDequeueComplete(operation, false); },
            replicatedStore_.Root.CreateAsyncOperationRoot());
        shouldPump = this->OnDequeueComplete(operation, true);

    } while (shouldPump);
}

bool ReplicatedStore::NotificationManager::OnDequeueComplete(
    AsyncOperationSPtr const & operation,
    bool expectedCompletedSynchronously)
{
    if (operation->CompletedSynchronously != expectedCompletedSynchronously) { return false; }

    std::unique_ptr<StoreItemListEnumeratorSPtr> itemUPtr;
    auto error = dispatchQueueSPtr_->EndDequeue(operation, itemUPtr);

    bool shouldPump = operation->CompletedSynchronously;
    bool scheduleDispatch = !shouldPump;

    if (error.IsSuccess())
    {
        if (itemUPtr)
        {
            replicatedStore_.PerfCounters.NotificationQueueSize.Value = dispatchQueueSPtr_->ItemCount;

            this->Dispatch(*itemUPtr);
        }
        else
        {
            replicatedStore_.PerfCounters.NotificationQueueSize.Value = 0;

            WriteInfo(
                TraceComponent,
                "{0} pumped null dispatch",
                this->TraceId);

            shouldPump = false;
            scheduleDispatch = false;

            dispatchDrainedEvent_.Set();
        }
    }
    else
    {
        WriteWarning(
            TraceComponent,
            "{0} dequeue failed: {1}",
            this->TraceId,
            error);
    }

    if (scheduleDispatch)
    {
        this->ScheduleDispatchPump();
    }

    return shouldPump;
}

void ReplicatedStore::NotificationManager::Dispatch(StoreItemListEnumeratorSPtr const & sPtr)
{
    if (dispatchError_.IsSuccess())
    {
        ReplicatedStoreEventSource::Trace->NotifyReplication(
            this->PartitionedReplicaId,
            sPtr->GetItemsSize(),
            sPtr->GetOperationLSN());

        auto ptr = Api::IStoreNotificationEnumeratorPtr(sPtr.get(), sPtr->CreateComponentRoot());

        dispatchError_ = secondaryEventHandler_->OnReplicationOperation(ptr);

        if (!dispatchError_.IsSuccess())
        {
            WriteWarning(
                TraceComponent,
                "{0} OnReplicationOperation() returned error {1}: details='{2}'",
                this->TraceId, 
                dispatchError_,
                dispatchError_.Message);

            if (notificationMode_ == SecondaryNotificationMode::NonBlockingQuorumAcked)
            {
                auto root = replicatedStore_.Root.CreateComponentRoot();
                
                // This will call into CancelInternal() in the secondary pump, which will in turn
                // call into DrainNotifications(). Post a thread to unblock the drain/dispatch.
                //
                Threadpool::Post([this, root]()
                { 
                    replicatedStore_.TryFaultStreamAndStopSecondaryPump(dispatchError_, ::FABRIC_FAULT_TYPE_TRANSIENT);
                });
            }
        }
    }
}

void ReplicatedStore::NotificationManager::StartDispatchingNotifications()
{
    if (this->IsNonBlockingQuorumAcked())
    {
        WriteInfo(
            TraceComponent,
            "{0} starting dispatch queue",
            this->TraceId);

        dispatchDrainedEvent_.Reset();

        dispatchQueueSPtr_ = ReaderQueue<StoreItemListEnumeratorSPtr>::Create();
        this->ScheduleDispatchPump();
    }
}

void ReplicatedStore::NotificationManager::DrainNotifications()
{
    if (!this->IsNonBlockingQuorumAcked() || !dispatchQueueSPtr_) { return; }

    {
        AcquireExclusiveLock lock(notificationBufferLock_);

        WriteInfo(
            TraceComponent,
            "{0} draining dispatch queue: buffer={1} queued={2}",
            this->TraceId,
            notificationBuffer_.size(),
            dispatchQueueSPtr_->ItemCount);

        while (!notificationBuffer_.empty())
        {
            auto item = notificationBuffer_.front();

            dispatchQueueSPtr_->EnqueueWithoutDispatch(std::make_unique<StoreItemListEnumeratorSPtr>(std::move(item)));

            notificationBuffer_.pop();
        }
    }

    dispatchQueueSPtr_->Dispatch();

    WriteInfo(
        TraceComponent,
        "{0} closing dispatch queue",
        this->TraceId);

    dispatchQueueSPtr_->Close();

    WriteInfo(
        TraceComponent,
        "{0} waiting for dispatch queue to drain",
        this->TraceId);

    dispatchDrainedEvent_.WaitOne();

    WriteInfo(
        TraceComponent,
        "{0} dispatch queued drained",
        this->TraceId);
}

void ReplicatedStore::NotificationManager::GetQueryStatus(
    /* [out] */ std::shared_ptr<std::wstring> & copyNotificationPrefix,
    /* [out] */ std::size_t & copyNotificationProgress)
{
    std::shared_ptr<StoreEnumerator> enumeratorSPtr;
    {
        AcquireReadLock lock(currentStoreEnumeratorLock_);

        enumeratorSPtr = currentStoreEnumeratorSPtr_;
    }

    if (enumeratorSPtr)
    {
        enumeratorSPtr->GetQueryStatus(
            copyNotificationPrefix,
            copyNotificationProgress);
    }
}

