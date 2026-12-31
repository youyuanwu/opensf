// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstddef>
#include "Common/Win32Types.h"

namespace Api
{
    class IKeyValueStoreReplica : public IStatefulServiceReplica
    {
    public:
        virtual ~IKeyValueStoreReplica() {};

        virtual Common::ErrorCode GetCurrentEpoch(
            /* [out] */ ::FABRIC_EPOCH & currentEpoch) = 0;

        virtual Common::ErrorCode UpdateReplicatorSettings(
            ::FABRIC_REPLICATOR_SETTINGS const & replicatorSettings) = 0;

        virtual Common::ErrorCode CreateTransaction(
            ::FABRIC_TRANSACTION_ISOLATION_LEVEL isolationLevel,
            /* [out] */ ITransactionPtr & transaction) = 0;

        virtual Common::ErrorCode CreateTransaction(
            ::FABRIC_TRANSACTION_ISOLATION_LEVEL isolationLevel,
            FABRIC_KEY_VALUE_STORE_TRANSACTION_SETTINGS const & settings,
            /* [out] */ ITransactionPtr & transaction) = 0;

        virtual Common::ErrorCode Add(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            Common::Win32Long valueSizeInBytes,
            const std::byte * value) = 0;

        virtual Common::ErrorCode Remove(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            ::FABRIC_SEQUENCE_NUMBER checkSequenceNumber) = 0;

        virtual Common::ErrorCode Update(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            Common::Win32Long valueSizeInBytes,
            const std::byte * value,
            ::FABRIC_SEQUENCE_NUMBER checkSequenceNumber) = 0;

        virtual Common::ErrorCode Get(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            /* [out] */ IKeyValueStoreItemResultPtr & itemResult) = 0;

        virtual Common::ErrorCode TryAdd(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            Common::Win32Long valueSizeInBytes,
            const std::byte * value,
            /* [out] */ bool & added) = 0;

        virtual Common::ErrorCode TryRemove(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            ::FABRIC_SEQUENCE_NUMBER checkSequenceNumber,
            /* [out] */ bool & exists) = 0;

        virtual Common::ErrorCode TryUpdate(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            Common::Win32Long valueSizeInBytes,
            const std::byte * value,
            ::FABRIC_SEQUENCE_NUMBER checkSequenceNumber,
            /* [out] */ bool & exists) = 0;

        virtual Common::ErrorCode TryGet(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            /* [out] */ IKeyValueStoreItemResultPtr & itemResult) = 0;

        virtual Common::ErrorCode GetMetadata(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            /* [out] */ IKeyValueStoreItemMetadataResultPtr & itemMetadataResult) = 0;

        virtual Common::ErrorCode TryGetMetadata(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            /* [out] */ IKeyValueStoreItemMetadataResultPtr & itemMetadataResult) = 0;

        virtual Common::ErrorCode Contains(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            /* [out] */ bool & result) = 0;

        virtual Common::ErrorCode Enumerate(
            ITransactionBasePtr const & transaction,
            /* [out] */ IKeyValueStoreItemEnumeratorPtr & itemEnumerator) = 0;

        virtual Common::ErrorCode EnumerateByKey(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            bool strictPrefix,
            /* [out] */ IKeyValueStoreItemEnumeratorPtr & itemEnumerator) = 0;

        virtual Common::ErrorCode EnumerateMetadata(
            ITransactionBasePtr const & transaction,
            /* [out] */ IKeyValueStoreItemMetadataEnumeratorPtr & itemMetadataEnumerator) = 0;

        virtual Common::ErrorCode EnumerateMetadataByKey(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            bool strictPrefix,
            /* [out] */ IKeyValueStoreItemMetadataEnumeratorPtr & itemMetadataEnumerator) = 0;

        virtual Common::ErrorCode Backup(
            std::wstring const & dir) = 0;

        virtual Common::AsyncOperationSPtr BeginBackup(
            /* [in] */ std::wstring const & backupDirectory,
            /* [in] */ FABRIC_STORE_BACKUP_OPTION backupOption,
            /* [in] */ IStorePostBackupHandlerPtr const & postBackupHandler,
            /* [in] */ Common::AsyncCallback const & callback,
            /* [in] */ Common::AsyncOperationSPtr const & parent) = 0;

        virtual Common::ErrorCode EndBackup(
            /* [in] */ Common::AsyncOperationSPtr const & operation) = 0;

        virtual Common::ErrorCode Restore(
            std::wstring const & dir) = 0;

        virtual Common::AsyncOperationSPtr BeginRestore(
            /* [in] */ std::wstring const & backupDirectory,
            Store::RestoreSettings const &,
            /* [in] */ Common::AsyncCallback const & callback,
            /* [in] */ Common::AsyncOperationSPtr const & parent) = 0;

        virtual Common::ErrorCode EndRestore(
            /* [in] */ Common::AsyncOperationSPtr const & operation) = 0;
    };
}
