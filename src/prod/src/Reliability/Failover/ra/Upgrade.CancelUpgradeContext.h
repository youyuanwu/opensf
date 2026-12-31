// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    namespace ReconfigurationAgentComponent
    {
        namespace Upgrade
        {
            class ICancelUpgradeContext
            {
                DENY_COPY(ICancelUpgradeContext);

            public:

                __declspec(property(get=get_InstanceId)) std::uint64_t InstanceId;
                std::uint64_t get_InstanceId() const { return instanceId_; }
            
                virtual void SendReply() = 0;

                virtual ~ICancelUpgradeContext()
                {
                }

            protected:
                ICancelUpgradeContext(std::uint64_t instanceId)
                : instanceId_(instanceId)
                {
                }

            private:
                std::uint64_t const instanceId_;
            };

            class CancelFabricUpgradeContext : public ICancelUpgradeContext
            {
                DENY_COPY(CancelFabricUpgradeContext);
            public:
                CancelFabricUpgradeContext(ServiceModel::FabricUpgradeSpecification && upgradeSpecification, ReconfigurationAgent & ra);

                void SendReply();

                static ICancelUpgradeContextSPtr Create(ServiceModel::FabricUpgradeSpecification && upgradeSpecification, ReconfigurationAgent & ra);

            private:
                ReconfigurationAgent & ra_;
                ServiceModel::FabricUpgradeSpecification const upgradeSpecification_;
            };

            class CancelApplicationUpgradeContext : public ICancelUpgradeContext
            {
                DENY_COPY(CancelApplicationUpgradeContext);

            public:
                CancelApplicationUpgradeContext(UpgradeDescription && upgradeDescription, ReconfigurationAgent & ra);

                void SendReply();

                static ICancelUpgradeContextSPtr Create(UpgradeDescription && upgradeDescription, ReconfigurationAgent & ra);

            private:
                ReconfigurationAgent & ra_;
                UpgradeDescription const upgradeDescription_;
            };
        }
    }
}


