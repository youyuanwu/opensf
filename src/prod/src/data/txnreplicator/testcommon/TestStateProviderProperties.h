// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    namespace TestCommon
    {
        class TestStateProviderProperties :
            public Data::Utilities::FileProperties
        {
            K_FORCE_SHARED(TestStateProviderProperties)

        public:
            static ktl::StatusCode Create(
                KAllocator & allocator,
                SPtr & result) noexcept;

        public:
            __declspec(property(get = get_TestStateProviderInfoHandle, put = put_TestStateProviderInfoHandle)) Data::Utilities::BlockHandle::SPtr TestStateProviderInfoHandle;
            Data::Utilities::BlockHandle::SPtr get_TestStateProviderInfoHandle() const { return testStateProviderInfoHandle_; }
            void put_TestStateProviderInfoHandle(Data::Utilities::BlockHandle & blocksHandle) { testStateProviderInfoHandle_ = &blocksHandle; }

        public:
            void Write(Data::Utilities::BinaryWriter & writer) override;

            void ReadProperty(
                Data::Utilities::BinaryReader & reader,
                KStringView const & property,
                std::uint32_t) override;

        private:
            // Keys for the properties
            const KStringView TestStateProviderPropertyName_ = L"TestStateProviderInfo";

            Data::Utilities::BlockHandle::SPtr testStateProviderInfoHandle_;
        };
    }
}
