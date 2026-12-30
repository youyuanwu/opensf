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
                /* [in] */ KAllocator & allocator,
                /* [out] */ SPtr & result) noexcept;

        public:
            __declspec(property(get = get_TestStateProviderInfoHandle, put = put_TestStateProviderInfoHandle)) Data::Utilities::BlockHandle::SPtr TestStateProviderInfoHandle;
            Data::Utilities::BlockHandle::SPtr get_TestStateProviderInfoHandle() const { return testStateProviderInfoHandle_; }
            void put_TestStateProviderInfoHandle(/* [in] */ Data::Utilities::BlockHandle & blocksHandle) { testStateProviderInfoHandle_ = &blocksHandle; }

        public:
            void Write(/* [in] */ Data::Utilities::BinaryWriter & writer) override;

            void ReadProperty(
                /* [in] */ Data::Utilities::BinaryReader & reader,
                /* [in] */ KStringView const & property,
                /* [in] */ std::uint32_t) override;

        private:
            // Keys for the properties
            const KStringView TestStateProviderPropertyName_ = L"TestStateProviderInfo";

            Data::Utilities::BlockHandle::SPtr testStateProviderInfoHandle_;
        };
    }
}
