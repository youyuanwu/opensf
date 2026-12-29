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
                Data::Utilities::PartitionedReplicaId const & traceId,
                Data::IComparer<KString::SPtr>& keyComparer,
                KDelegate<std::uint32_t(const KString::SPtr& Key)> func,
                KAllocator& allocator,
                KUriView& name,
                std::int64_t stateProviderId,
                Data::StateManager::IStateSerializer<KString::SPtr>& keySerializer,
                Data::StateManager::IStateSerializer<KBuffer::SPtr>& valueSerializer,
                IStore<KString::SPtr, KBuffer::SPtr>::SPtr& result);
        };
    }
}
