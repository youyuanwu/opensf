// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace StateManager
    {
        class FactoryArguments
        {
        public:
            __declspec(property(get = get_Name)) KUri::CSPtr Name;
            KUri::CSPtr get_Name() const;

            __declspec(property(get = get_StateProviderId)) std::int64_t StateProviderId;
            std::int64_t get_StateProviderId() const;

            __declspec(property(get = get_TypeName)) KString::CSPtr TypeName;
            KString::CSPtr get_TypeName() const;

            __declspec(property(get = get_PartitionId)) KGuid PartitionId;
            KGuid get_PartitionId() const;

            __declspec(property(get = get_ReplicaId)) std::int64_t ReplicaId;
            std::int64_t get_ReplicaId() const;

            __declspec(property(get = get_InitializationParameters)) Data::Utilities::OperationData::CSPtr InitializationParameters;
            Data::Utilities::OperationData::CSPtr get_InitializationParameters() const;

        public:
            NOFAIL FactoryArguments(
                /* [in] */ KUri const & name,
                /* [in] */ std::int64_t stateProviderId,
                /* [in] */ KString const & typeName,
                /* [in] */ KGuid const & partitionId,
                /* [in] */ std::int64_t replicaId,
                /* [in][optional] */ Data::Utilities::OperationData const * const initializationParameters = nullptr) noexcept;

        private:
            KUri::CSPtr name_;
            std::int64_t stateProviderId_;
            KString::CSPtr typeName_;
            KGuid partitionId_;
            std::int64_t replicaId_;
            Data::Utilities::OperationData::CSPtr initializationParameters_;
        };
    }
}
