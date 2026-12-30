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
            /* [out] */ FabricData::SPtr& spData,
            /* [in] */ KAllocator& allocator,
            /* [in] */ IDnsTracer& tracer
        );

    private:
        FabricData(
            /* [in] */ IDnsTracer& tracer
        );

    public:
        // IFabricData Impl
        virtual bool DeserializeServiceEndpoints(
            /* [in] */ IFabricResolvedServicePartitionResult&,
            /* [out] */ KArray<KString::SPtr>&
        ) const override;

        virtual bool DeserializePropertyValue(
            /* [in] */ IFabricPropertyValueResult&,
            /* [out] */ KString::SPtr&
        ) const override;

    public:
        static bool SerializeServiceEndpoints(
            /* [in] */ LPCWSTR wszEndpoint,
            /* [out] */ KString& result
        );

    private:
        IDnsTracer& _tracer;
    };
}
