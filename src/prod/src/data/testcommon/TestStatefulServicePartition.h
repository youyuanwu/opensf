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
            static SPtr Create(KAllocator & allocator);
            static SPtr Create(KGuid partitionId,KAllocator & allocator);

            ktl::StatusCode GetPartitionInfo(const FABRIC_SERVICE_PARTITION_INFORMATION** BufferedValue) override;
            
            ktl::StatusCode GetReadStatus(FABRIC_SERVICE_PARTITION_ACCESS_STATUS* ReadStatus) override;

            ktl::StatusCode GetWriteStatus(FABRIC_SERVICE_PARTITION_ACCESS_STATUS* WriteStatus) override;
            
            ktl::StatusCode ReportFault(FABRIC_FAULT_TYPE FaultType) override;

        public: // Test APIs.
            void SetReadStatus(FABRIC_SERVICE_PARTITION_ACCESS_STATUS readStatus);
            void SetWriteStatus(FABRIC_SERVICE_PARTITION_ACCESS_STATUS writeStatus);

        private:
            TestStatefulServicePartition(KGuid partitionId);

        private:
            FABRIC_SERVICE_PARTITION_ACCESS_STATUS readStatus_;
            FABRIC_SERVICE_PARTITION_ACCESS_STATUS writeStatus_;
            FABRIC_SERVICE_PARTITION_INFORMATION partitionInfo_;
            FABRIC_SINGLETON_PARTITION_INFORMATION singletonPartitionInfo_;
        };
    }
}
