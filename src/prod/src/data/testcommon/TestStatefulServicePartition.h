// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Data
{
    namespace TestCommon
    {
        class TestStatefulServicePartition final
            : public Utilities::IStatefulPartition
        {
            K_FORCE_SHARED(TestStatefulServicePartition)

        public:
            static SPtr Create(/* [in] */ KAllocator & allocator);
            static SPtr Create(/* [in] */ KGuid partitionId,/* [in] */ KAllocator & allocator);

            ktl::StatusCode GetPartitionInfo(/* [out] */ const FABRIC_SERVICE_PARTITION_INFORMATION** BufferedValue) override;
            
            ktl::StatusCode GetReadStatus(/* [out] */ FABRIC_SERVICE_PARTITION_ACCESS_STATUS* ReadStatus) override;

            ktl::StatusCode GetWriteStatus(/* [out] */ FABRIC_SERVICE_PARTITION_ACCESS_STATUS* WriteStatus) override;
            
            ktl::StatusCode ReportFault(/* [in] */ FABRIC_FAULT_TYPE FaultType) override;

        public: // Test APIs.
            void SetReadStatus(FABRIC_SERVICE_PARTITION_ACCESS_STATUS readStatus);
            void SetWriteStatus(FABRIC_SERVICE_PARTITION_ACCESS_STATUS writeStatus);

        private:
            TestStatefulServicePartition(/* [in] */ KGuid partitionId);

        private:
            FABRIC_SERVICE_PARTITION_ACCESS_STATUS readStatus_;
            FABRIC_SERVICE_PARTITION_ACCESS_STATUS writeStatus_;
            FABRIC_SERVICE_PARTITION_INFORMATION partitionInfo_;
            FABRIC_SINGLETON_PARTITION_INFORMATION singletonPartitionInfo_;
        };
    }
}
