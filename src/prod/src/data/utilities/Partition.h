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
                /* [in] */ IFabricStatefulServicePartition & fabricPartition,
                /* [in] */ KAllocator & allocator,
                /* [out] */ IStatefulPartition::SPtr & result);

            NTSTATUS GetPartitionInfo(/* [out] */ const FABRIC_SERVICE_PARTITION_INFORMATION** partitionInfo) override;

            NTSTATUS GetReadStatus(/* [out] */ FABRIC_SERVICE_PARTITION_ACCESS_STATUS* readStatus) override;

            NTSTATUS GetWriteStatus(/* [out] */ FABRIC_SERVICE_PARTITION_ACCESS_STATUS* writeStatus) override;

            NTSTATUS ReportFault(/* [in] */ FABRIC_FAULT_TYPE faultType) override;

        private:

            Partition(/* [in] */ IFabricStatefulServicePartition & FabricServicePartition);

            Common::ComPointer<IFabricStatefulServicePartition> fabricServicePartition_;
        };
    }
}
