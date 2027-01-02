// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Management
{
    namespace FaultAnalysisService
    {
        struct EventContextMap
            : public Serialization::FabricSerializable
            , public Common::IFabricJsonSerializable
        {
        public:
            EventContextMap();
            EventContextMap(EventContextMap const & other) = default;
            EventContextMap(EventContextMap && other) = default;
            EventContextMap & operator = (EventContextMap const & other) = default;
            EventContextMap & operator = (EventContextMap && other) = default;

            Common::ErrorCode FromPublicApi(
                FABRIC_EVENT_CONTEXT_MAP const & publicEventContextMap);

            static Common::ErrorCode FromPublicApiMap(
                FABRIC_EVENT_CONTEXT_MAP const & publicEventContextMap,
                /* [in][out] */ std::map<std::wstring, std::wstring> & map);

            Common::ErrorCode ToPublicApi(
                /* [in] */ Common::ScopedHeap & heap,
                /* [out] */ FABRIC_EVENT_CONTEXT_MAP & publicEventContextMap) const;

            FABRIC_FIELDS_01(map_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:
            std::map<std::wstring, std::wstring> map_;

        public:
            static constexpr auto json_fields = std::tuple{
                "Map", Common::JsonSimpleMapMember<&EventContextMap::map_, [](auto const &) { return true; }>{}};
        };
    }
}
