// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Interop
    {
        class StateProviderFactory :
            public KObject<StateProviderFactory>,
            public KShared<StateProviderFactory>,
            public Data::StateManager::IStateProvider2Factory
        {
            K_FORCE_SHARED(StateProviderFactory)
            K_SHARED_INTERFACE_IMP(IStateProvider2Factory)

        public:
            ktl::StatusCode Create(
                /* [in] */ Data::StateManager::FactoryArguments const & factoryArguments,
                /* [out] */ TxnReplicator::IStateProvider2::SPtr & stateProvider) noexcept override;
            
            static ktl::StatusCode Create(
                /* [in] */ KAllocator& allocator,
                /* [out] */ StateProviderFactory::SPtr& factory);

        private:

            StateProviderFactory(
                /* [in] */ Data::StateManager::IStateProvider2Factory* storeFactory,
                /* [in] */ Data::StateManager::IStateProvider2Factory* rcqFactory);

            Data::StateManager::IStateProvider2Factory::SPtr storeFactory_;
            Data::StateManager::IStateProvider2Factory::SPtr rcqFactory_;
        };
    }
}
