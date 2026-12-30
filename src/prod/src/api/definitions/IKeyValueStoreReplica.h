// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include "Common/Win32Types.h"

namespace Api
{
    class IKeyValueStoreReplica : public IStatefulServiceReplica
    {
    public:
        virtual ~IKeyValueStoreReplica() {};

        virtual Common::ErrorCode GetCurrentEpoch(
            ::FABRIC_EPOCH & currentEpoch) = 0;

        virtual Common::ErrorCode UpdateReplicatorSettings(
            ::FABRIC_REPLICATOR_SETTINGS const & replicatorSettings) = 0;

        virtual Common::ErrorCode CreateTransaction(
            ::FABRIC_TRANSACTION_ISOLATION_LEVEL isolationLevel,
            ITransactionPtr & transaction) = 0;

        virtual Common::ErrorCode CreateTransaction(
            ::FABRIC_TRANSACTION_ISOLATION_LEVEL isolationLevel,
            FABRIC_KEY_VALUE_STORE_TRANSACTION_SETTINGS const & settings,
            ITransactionPtr & transaction) = 0;

        virtual Common::ErrorCode Add(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            Common::Win32Long valueSizeInBytes,
            const unsigned char * value) = 0;

        virtual Common::ErrorCode Remove(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            ::FABRIC_SEQUENCE_NUMBER checkSequenceNumber) = 0;

        virtual Common::ErrorCode Update(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            Common::Win32Long valueSizeInBytes,
            const unsigned char * value,
            ::FABRIC_SEQUENCE_NUMBER checkSequenceNumber) = 0;

        virtual Common::ErrorCode Get(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            IKeyValueStoreItemResultPtr & itemResult) = 0;

        virtual Common::ErrorCode TryAdd(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            Common::Win32Long valueSizeInBytes,
            const unsigned char * value,
            bool & added) = 0;

        virtual Common::ErrorCode TryRemove(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            ::FABRIC_SEQUENCE_NUMBER checkSequenceNumber,
            bool & exists) = 0;

        virtual Common::ErrorCode TryUpdate(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            Common::Win32Long valueSizeInBytes,
            const unsigned char * value,
            ::FABRIC_SEQUENCE_NUMBER checkSequenceNumber,
            bool & exists) = 0;

        virtual Common::ErrorCode TryGet(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            IKeyValueStoreItemResultPtr & itemResult) = 0;

        virtual Common::ErrorCode GetMetadata(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            IKeyValueStoreItemMetadataResultPtr & itemMetadataResult) = 0;

        virtual Common::ErrorCode TryGetMetadata(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            IKeyValueStoreItemMetadataResultPtr & itemMetadataResult) = 0;

        virtual Common::ErrorCode Contains(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            bool & result) = 0;

        virtual Common::ErrorCode Enumerate(
            ITransactionBasePtr const & transaction,
            IKeyValueStoreItemEnumeratorPtr & itemEnumerator) = 0;

        virtual Common::ErrorCode EnumerateByKey(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            bool strictPrefix,
            IKeyValueStoreItemEnumeratorPtr & itemEnumerator) = 0;

        virtual Common::ErrorCode EnumerateMetadata(
            ITransactionBasePtr const & transaction,
            IKeyValueStoreItemMetadataEnumeratorPtr & itemMetadataEnumerator) = 0;

        virtual Common::ErrorCode EnumerateMetadataByKey(
            ITransactionBasePtr const & transaction,
            std::wstring const & key,
            bool strictPrefix,
            IKeyValueStoreItemMetadataEnumeratorPtr & itemMetadataEnumerator) = 0;

        virtual Common::ErrorCode Backup(
            std::wstring const & dir) = 0;

        virtual Common::AsyncOperationSPtr BeginBackup(
            std::wstring const & backupDirectory,
            FABRIC_STORE_BACKUP_OPTION backupOption,
            IStorePostBackupHandlerPtr const & postBackupHandler,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent) = 0;

        virtual Common::ErrorCode EndBackup(
            Common::AsyncOperationSPtr const & operation) = 0;

        virtual Common::ErrorCode Restore(
            std::wstring const & dir) = 0;

        virtual Common::AsyncOperationSPtr BeginRestore(
            std::wstring const & backupDirectory,
            Store::RestoreSettings const &,
            Common::AsyncCallback const & callback,
            Common::AsyncOperationSPtr const & parent) = 0;

        virtual Common::ErrorCode EndRestore(
            Common::AsyncOperationSPtr const & operation) = 0;
    };
}
