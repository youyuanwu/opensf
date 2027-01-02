// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Management
{
    namespace RepairManager
    {
        class NodeRepairTargetDescription 
            : public RepairTargetDescriptionBase
        {
        public:
            NodeRepairTargetDescription();
            NodeRepairTargetDescription(NodeRepairTargetDescription const &);
            NodeRepairTargetDescription(NodeRepairTargetDescription &&);

            bool operator == (RepairTargetDescriptionBase const & other) const override;

            Common::ErrorCode FromPublicApi(FABRIC_REPAIR_TARGET_DESCRIPTION const &) override;
            void ToPublicApi(/* [in] */ Common::ScopedHeap &, /* [out] */ FABRIC_REPAIR_TARGET_DESCRIPTION &) const override;

            void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const override;

            bool IsValid() const override;

            RepairTargetDescriptionBaseSPtr Clone() const override;

            FABRIC_FIELDS_01(nodeList_);

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

        private:
            std::vector<std::wstring> nodeList_;

        public:
            static constexpr auto json_fields = std::tuple_cat(json_base_fields,
                std::tuple{
                    "NodeNames", &NodeRepairTargetDescription::nodeList_});
        };

        DEFINE_REPAIR_TARGET_ACTIVATOR(NodeRepairTargetDescription, FABRIC_REPAIR_TARGET_KIND_NODE)
    }
}
