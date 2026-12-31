// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Management
{
    namespace FaultAnalysisService
    {
        class StartNodeTransitionDescription
            : public Serialization::FabricSerializable
        {
        public:

            StartNodeTransitionDescription();
            StartNodeTransitionDescription(StartNodeTransitionDescription const &);
            StartNodeTransitionDescription(StartNodeTransitionDescription &&);
            StartNodeTransitionDescription & operator = (StartNodeTransitionDescription && other);

            StartNodeTransitionDescription(
                FABRIC_NODE_TRANSITION_TYPE nodeTransitionType,
                Common::Guid const & operationId,
                std::wstring const & nodeName,
                std::uint64_t nodeInstanceId,
                std::uint32_t stopDurationInSeconds);
            
            __declspec(property(get = get_OperationId)) Common::Guid const & OperationId;
            __declspec(property(get = get_NodeTransitionType)) FABRIC_NODE_TRANSITION_TYPE NodeTransitionType;
            __declspec(property(get = get_NodeName)) std::wstring const & NodeName;
            __declspec(property(get = get_NodeInstanceId)) std::uint64_t NodeInstanceId;
            __declspec(property(get = get_StopDurationInSeconds)) std::uint32_t StopDurationInSeconds;

            Common::Guid const & get_OperationId() const { return operationId_; }
            FABRIC_NODE_TRANSITION_TYPE  get_NodeTransitionType() const { return nodeTransitionType_; }
            std::wstring const & get_NodeName() const { return nodeName_; }
            std::uint64_t get_NodeInstanceId() const { return instanceId_; }
            std::uint32_t get_StopDurationInSeconds() const { return stopDurationInSeconds_; }
            
            Common::ErrorCode FromPublicApi(FABRIC_NODE_TRANSITION_DESCRIPTION const &);
            void ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_NODE_TRANSITION_DESCRIPTION &) const;

            FABRIC_FIELDS_05(
                nodeTransitionType_,
                operationId_,
                nodeName_,
                instanceId_,
                stopDurationInSeconds_);

        private:
            FABRIC_NODE_TRANSITION_TYPE nodeTransitionType_;
            Common::Guid operationId_;

            std::wstring nodeName_;
            std::uint64_t instanceId_;

            // stop only
            std::uint32_t stopDurationInSeconds_;
        };
    }
}
