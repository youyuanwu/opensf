// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/ByteBufferTypes.h"
#include "Common/DateTimeInterop.h"
#include "Store/StoreBase.h"

namespace Store
{
    class IStoreBase : public StoreBase
    {
    public:
        class TransactionBase;
        typedef std::shared_ptr<TransactionBase> TransactionSPtr;

        class EnumerationBase;
        typedef std::shared_ptr<EnumerationBase> EnumerationSPtr;

    public:

        //
        // Default isolation level for the ILocalStore instance
        //
        virtual ::FABRIC_TRANSACTION_ISOLATION_LEVEL GetDefaultIsolationLevel() = 0;

        //
        // Called to set/change the default isolation level of the ILocalStore instance
        //
        virtual Common::ErrorCode SetDefaultIsolationLevel(::FABRIC_TRANSACTION_ISOLATION_LEVEL isolationLevel)
        {
            return GetDefaultIsolationLevel() == isolationLevel ? Common::ErrorCodeValue::Success : Common::ErrorCodeValue::InvalidOperation;
        }

        //
        // Create a transaction with the specific isolation level
        //
        virtual Common::ErrorCode CreateTransaction(
            /* [in] */ ::FABRIC_TRANSACTION_ISOLATION_LEVEL isolationLevel,
            /* [out] */ TransactionSPtr & transactionSPtr)
        {
            return GetDefaultIsolationLevel() == isolationLevel ? CreateTransaction(transactionSPtr) : Common::ErrorCodeValue::InvalidOperation;
        }

        //
        // Create a transaction with the default isolation level of the ILocalStore instance
        //
        virtual Common::ErrorCode CreateTransaction(
            /* [out] */ TransactionSPtr & transactionSPtr) = 0;

        virtual FILETIME GetStoreUtcFILETIME() = 0;

        class TransactionBase
        {
        public:
            virtual void Abort() { }

            virtual Common::ErrorCode CheckAborted() { return Common::ErrorCodeValue::Success; }

            virtual Common::AsyncOperationSPtr BeginCommit(
                /* [in] */ Common::TimeSpan const timeout,
                /* [in] */ Common::AsyncCallback const & callback,
                /* [in] */ Common::AsyncOperationSPtr const & state)
            {
                auto error = Commit(timeout);
                return Common::AsyncOperation::CreateAndStart<Common::CompletedAsyncOperation>(error, callback, state);
            }

            virtual Common::ErrorCode EndCommit(
                /* [in] */ Common::AsyncOperationSPtr const & operation,
                /* [out] */ ::FABRIC_SEQUENCE_NUMBER & commitSequenceNumber)
            {
                commitSequenceNumber = -1;
                return Common::AsyncOperation::End<Common::CompletedAsyncOperation>(operation)->Error;
            }

            virtual Common::ErrorCode EndCommit(
                /* [in] */ Common::AsyncOperationSPtr const & operation)
            {
                ::FABRIC_SEQUENCE_NUMBER dontCareSequenceNumber;
                return EndCommit(operation, dontCareSequenceNumber);
            }

            virtual Common::ErrorCode Commit(
                /* [in] */ Common::TimeSpan const timeout = Common::TimeSpan::MaxValue)
            {
                ::FABRIC_SEQUENCE_NUMBER dontCareSequenceNumber;
                return Commit(dontCareSequenceNumber, timeout);
            }

            virtual Common::ErrorCode Commit(
                /* [out] */ ::FABRIC_SEQUENCE_NUMBER & commitSequenceNumber,
                /* [in] */ Common::TimeSpan const timeout = Common::TimeSpan::MaxValue) = 0;

            virtual Common::AsyncOperationSPtr BeginRollback(
                /* [in] */ Common::AsyncCallback const & callback,
                /* [in] */ Common::AsyncOperationSPtr const & state)
            {
                Rollback();
                return Common::AsyncOperation::CreateAndStart<Common::CompletedAsyncOperation>(Common::ErrorCodeValue::Success, callback, state);
            }

            virtual void EndRollback(
                /* [in] */ Common::AsyncOperationSPtr const & operation)
            {
                Common::AsyncOperation::End<Common::CompletedAsyncOperation>(operation);
            }

            virtual void Rollback() = 0;
        };

        // Creates a context for enumerating all items in the store of a given type, and
        // optionally starting at a given key.  The type must match exactly, and the order of
        // items must be in sorted key order.
        virtual Common::ErrorCode CreateEnumerationByTypeAndKey(
            /* [in] */ TransactionSPtr const & transaction,
            /* [in] */ std::wstring const & type,
            /* [in] */ std::wstring const & keyStart,
            /* [out] */ EnumerationSPtr & enumerationSPtr) = 0;

        // V2 stack enumeration creation has an initialization cost that's
        // linear wrt the amount of data in the store (it will linearly scan to
        // the first key match). Expose an exact read interface to optimize
        // for V2 stack reads and avoid enumeration where possible.
        //
        virtual Common::ErrorCode ReadExact(
            /* [in] */ TransactionSPtr const & tx,
            /* [in] */ std::wstring const & type,
            /* [in] */ std::wstring const & key,
            /* [out] */ Common::ByteBuffer & value,
            /* [out] */ FABRIC_SEQUENCE_NUMBER & operationLsn)
        {
            FILETIME unusedLastModified;
            return ReadExact(tx, type, key, value, operationLsn, unusedLastModified);
        }

        virtual Common::ErrorCode ReadExact(
            /* [in] */ TransactionSPtr const & tx,
            /* [in] */ std::wstring const & type,
            /* [in] */ std::wstring const & key,
            /* [out] */ Common::ByteBuffer & value,
            /* [out] */ FABRIC_SEQUENCE_NUMBER & operationLsn,
            /* [out] */ FILETIME & lastModified)
        {
            EnumerationSPtr enumSPtr;
            auto error = this->CreateEnumerationByTypeAndKey(tx, type, key, enumSPtr);
            if (!error.IsSuccess()) { return error; }

            error = enumSPtr->MoveNext();
            if (error.IsError(Common::ErrorCodeValue::EnumerationCompleted)) { return Common::ErrorCodeValue::NotFound; }
            if (!error.IsSuccess()) { return error; }

            std::wstring currentType;
            error = enumSPtr->CurrentType(currentType);
            if (!error.IsSuccess()) { return error; }
            
            std::wstring currentKey;
            error = enumSPtr->CurrentKey(currentKey);
            if (!error.IsSuccess()) { return error; }

            if (currentType == type && currentKey == key)
            {
                error = enumSPtr->CurrentValue(value);
                if (!error.IsSuccess()) { return error; }

                error = enumSPtr->CurrentOperationLSN(operationLsn);
                if (!error.IsSuccess()) { return error; }

                error = enumSPtr->CurrentLastModifiedFILETIME(lastModified);
                if (!error.IsSuccess()) { return error; }
            }
            else
            {
                error = Common::ErrorCodeValue::NotFound;
            }

            return error;
        }

        class EnumerationBase
        {
        public:
            virtual ~EnumerationBase() { }
            virtual Common::ErrorCode MoveNext() = 0;
            virtual Common::ErrorCode CurrentOperationLSN(/* [in][out] */ FABRIC_SEQUENCE_NUMBER & operationNumber) = 0;
            virtual Common::ErrorCode CurrentLastModifiedFILETIME(/* [in][out] */ FILETIME & fileTime) = 0;
            virtual Common::ErrorCode CurrentLastModifiedOnPrimaryFILETIME(/* [in][out] */ FILETIME & fileTime) = 0;

            // Clears current contents and resizes to the size of the value.
            virtual Common::ErrorCode CurrentType(/* [in][out] */ std::wstring & buffer) = 0;
            virtual Common::ErrorCode CurrentKey(/* [in][out] */ std::wstring & buffer) = 0;
            virtual Common::ErrorCode CurrentValue(/* [in][out] */ Common::ByteBuffer & buffer) = 0;
            virtual Common::ErrorCode CurrentValueSize(/* [in][out] */ size_t & size) = 0;
        };

    protected:
        template <class TDerived>
        TDerived & CastTransaction(
            /* [in] */ IStoreBase::TransactionSPtr const & transaction)
        {
            return *(static_cast<TDerived *>(transaction.get()));
        }

        template <class TDerived>
        std::shared_ptr<TDerived> CastTransactionSPtr(
            /* [in] */ IStoreBase::TransactionSPtr const & transaction)
        {
            return std::dynamic_pointer_cast<TDerived>(transaction);
        }
    };
}
