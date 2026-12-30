// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace Utilities
    {
        class Partition final
            : public IStatefulPartition
        {
            K_FORCE_SHARED(Partition)

        public:

            static NTSTATUS Create(
                IFabricStatefulServicePartition & fabricPartition,
                KAllocator & allocator,
                IStatefulPartition::SPtr & result);

            NTSTATUS GetPartitionInfo(const FABRIC_SERVICE_PARTITION_INFORMATION** partitionInfo) override;

            NTSTATUS GetReadStatus(FABRIC_SERVICE_PARTITION_ACCESS_STATUS* readStatus) override;

            NTSTATUS GetWriteStatus(FABRIC_SERVICE_PARTITION_ACCESS_STATUS* writeStatus) override;

            NTSTATUS ReportFault(FABRIC_FAULT_TYPE faultType) override;

        private:

            Partition(IFabricStatefulServicePartition & FabricServicePartition);

            Common::ComPointer<IFabricStatefulServicePartition> fabricServicePartition_;
        };
    }
}
