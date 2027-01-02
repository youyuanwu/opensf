// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

#include "Management/FaultAnalysisService/FaultAnalysisServiceConfig.h"

namespace Management
{
    namespace FaultAnalysisService
    {
        class ChaosTargetFilter
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
        {
        public:

            ChaosTargetFilter();
            ChaosTargetFilter(ChaosTargetFilter const &) = default;
            ChaosTargetFilter(ChaosTargetFilter &&) = default;

            __declspec(property(get = get_NodeTypeInclusionList)) Common::StringCollection const & NodeTypeInclusionList;
            Common::StringCollection const & get_NodeTypeInclusionList() const { return nodeTypeInclusionList_; }

            __declspec(property(get = get_ApplicationInclusionList)) Common::StringCollection const & ApplicationInclusionList;
            Common::StringCollection const & get_ApplicationInclusionList() const { return applicationInclusionList_; }

            Common::ErrorCode FromPublicApi(FABRIC_CHAOS_TARGET_FILTER const &);
            Common::ErrorCode ToPublicApi(/* [in] */ Common::ScopedHeap & heap, /* [out] */ FABRIC_CHAOS_TARGET_FILTER &) const;

            Common::ErrorCode Validate() const;

            FABRIC_FIELDS_02(
                nodeTypeInclusionList_,
                applicationInclusionList_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:

            Common::StringCollection nodeTypeInclusionList_;
            Common::StringCollection applicationInclusionList_;

        public:
            static constexpr auto json_fields = std::tuple{
                "NodeTypeInclusionList", &ChaosTargetFilter::nodeTypeInclusionList_,
                "ApplicationInclusionList", &ChaosTargetFilter::applicationInclusionList_};
        };
    }
}
