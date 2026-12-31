// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Store
{
    class FabricTimeData : public StoreData
    {
        DENY_COPY(FabricTimeData);
    public:
        FabricTimeData();
        FabricTimeData(std::int64_t logicalTimeStamp);
        void Start();
        virtual ~FabricTimeData();        
        std::int64_t RefreshAndGetCurrentStoreTime();
        virtual std::wstring const & get_Type() const;
        virtual std::wstring ConstructKey() const;
        virtual void WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const ;

        FABRIC_FIELDS_01(logicalTimeStamp_);
    private:
        std::int64_t logicalTimeStamp_;
        Common::Stopwatch inMemoryStopWatch_;
    };
     
}
