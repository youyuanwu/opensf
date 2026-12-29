// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#define STORE_STATE_PROVIDER_FACTORY_TAG 'fpSS'

namespace Data
{
    namespace TStore
    {
        class StoreStateProviderFactory :
            public KObject<StoreStateProviderFactory>,
            public KShared<StoreStateProviderFactory>,
            public Data::StateManager::IStateProvider2Factory
        {
            K_FORCE_SHARED(StoreStateProviderFactory)
            K_SHARED_INTERFACE_IMP(IStateProvider2Factory)

        public:

            ktl::StatusCode Create(
                Data::StateManager::FactoryArguments const & factoryArguments,
                TxnReplicator::IStateProvider2::SPtr & stateProvider) noexcept override;

            static SPtr CreateLongStringUTF8Factory(KAllocator& allocator);

            static SPtr CreateIntIntFactory(KAllocator& allocator);

            static SPtr CreateStringUTF8BufferFactory(KAllocator& allocator);

            static SPtr CreateNullableStringUTF8BufferFactory(KAllocator& allocator);

            static SPtr CreateStringUTF16BufferFactory(KAllocator& allocator);

            static SPtr CreateLongBufferFactory(KAllocator& allocator);

            static SPtr CreateBufferBufferFactory(KAllocator& allocator);

            enum FactoryDataType : int
            {
                IntInt = 0,

                LongStringUTF8 = 1,

                StringUTF8Buffer = 2,

                StringUTF16Buffer = 3,

                LongBuffer = 4,

                BufferBuffer = 5,

                NullableStringUTF8Buffer = 6
            };

        private:

            void CreateIntKeyIntValueStore(
                Data::StateManager::FactoryArguments const & factoryArguments,
                TxnReplicator::IStateProvider2::SPtr & stateProvider);

            void CreateLongKeyStringUTF8ValueStore(
                Data::StateManager::FactoryArguments const & factoryArguments,
                TxnReplicator::IStateProvider2::SPtr & stateProvider);

            void CreateStringUTF8KeyBufferValueStore(
                Data::StateManager::FactoryArguments const & factoryArguments,
                TxnReplicator::IStateProvider2::SPtr & stateProvider);

            void CreateNullableStringUTF8KeyBufferValueStore(
                Data::StateManager::FactoryArguments const & factoryArguments,
                TxnReplicator::IStateProvider2::SPtr & stateProvider);

            void CreateStringUTF16KeyBufferValueStore(
                Data::StateManager::FactoryArguments const & factoryArguments,
                TxnReplicator::IStateProvider2::SPtr & stateProvider);

            void CreateLongKeyBufferValueStore(
                Data::StateManager::FactoryArguments const & factoryArguments,
                TxnReplicator::IStateProvider2::SPtr & stateProvider);

            void CreateBufferKeyBufferValueStore(
                Data::StateManager::FactoryArguments const & factoryArguments,
                TxnReplicator::IStateProvider2::SPtr & stateProvider);

            StoreStateProviderFactory(FactoryDataType type);

            FactoryDataType type_;
        };
    }
}
