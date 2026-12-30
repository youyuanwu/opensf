// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Api
{
    class ComKeyValueStoreReplicaFactory
    {
    public:
        ComKeyValueStoreReplicaFactory(IKeyValueStoreReplicaFactoryPtr const & impl);
        virtual ~ComKeyValueStoreReplicaFactory();

        /* [entry] */ HRESULT FabricCreateKeyValueStoreReplica( 
            /* [in] */ REFIID riid,
            /* [in] */ LPCWSTR storeName,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ FABRIC_REPLICA_ID replicaId,
            /* [in] */ FABRIC_URI serviceName,
            /* [in] */ const FABRIC_REPLICATOR_SETTINGS *replicatorSettings,
            /* [in] */ const FABRIC_KEY_VALUE_STORE_REPLICA_SETTINGS *kvsSettings,
            /* [in] */ FABRIC_LOCAL_STORE_KIND localStoreKind,
            /* [in] */ void *localStoreSettings,
            /* [in][optional] */ IFabricStoreEventHandler *storeEventHandler,
            /* [in][optional] */ IFabricSecondaryEventHandler *secondaryEventHandler,
            /* [in] */ IClientFactoryPtr const & clientFactory,
            /* [retval][out][nullable_result] */ void **keyValueStore);
        
        /* [entry] */ HRESULT FabricCreateKeyValueStoreReplica_V2( 
            /* [in] */ REFIID riid,
            /* [in] */ FABRIC_PARTITION_ID partitionId,
            /* [in] */ FABRIC_REPLICA_ID replicaId,
            /* [in] */ const FABRIC_KEY_VALUE_STORE_REPLICA_SETTINGS_V2 *kvsSettings,
            /* [in] */ const FABRIC_REPLICATOR_SETTINGS *replicatorSettings,
            /* [in][optional] */ IFabricStoreEventHandler *storeEventHandler,
            /* [in][optional] */ IFabricSecondaryEventHandler *secondaryEventHandler,
            /* [retval][out][nullable_result] */ void **keyValueStore);
        
    private:
        HRESULT GetValidatedSettings(const FABRIC_REPLICATOR_SETTINGS *replicatorSettings, /* [out] */ FABRIC_REPLICATOR_SETTINGS &);

        IKeyValueStoreReplicaFactoryPtr impl_;
    };
}
