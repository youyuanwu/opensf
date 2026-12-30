// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace TStore
    {
        class Factory
        {
        public:
            static ktl::StatusCode Create(
                /* [in] */ Data::Utilities::PartitionedReplicaId const & traceId,
                /* [in] */ Data::IComparer<KString::SPtr>& keyComparer,
                /* [in] */ KDelegate<std::uint32_t(const KString::SPtr& Key)> func,
                /* [in] */ KAllocator& allocator,
                /* [in] */ KUriView& name,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ Data::StateManager::IStateSerializer<KString::SPtr>& keySerializer,
                /* [in] */ Data::StateManager::IStateSerializer<KBuffer::SPtr>& valueSerializer,
                /* [out] */ IStore<KString::SPtr, KBuffer::SPtr>::SPtr& result);
        };
    }
}
