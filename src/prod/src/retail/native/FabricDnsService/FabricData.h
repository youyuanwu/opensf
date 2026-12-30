// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace DNS
{
    using ::_delete;

    class FabricData :
        public KShared<FabricData>,
        public IFabricData
    {
        K_FORCE_SHARED(FabricData);
        K_SHARED_INTERFACE_IMP(IFabricData);

    public:
        static void Create(
            FabricData::SPtr& spData,
            KAllocator& allocator,
            IDnsTracer& tracer
        );

    private:
        FabricData(
            IDnsTracer& tracer
        );

    public:
        // IFabricData Impl
        virtual bool DeserializeServiceEndpoints(
            IFabricResolvedServicePartitionResult&,
            KArray<KString::SPtr>&
        ) const override;

        virtual bool DeserializePropertyValue(
            IFabricPropertyValueResult&,
            KString::SPtr&
        ) const override;

    public:
        static bool SerializeServiceEndpoints(
            LPCWSTR wszEndpoint,
            KString& result
        );

    private:
        IDnsTracer& _tracer;
    };
}
