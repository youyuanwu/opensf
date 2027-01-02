// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace ServiceModel
{
    namespace ModelV2
    {
        struct AddRemoveReplicaScalingMechanism;
        using AddRemoveReplicaScalingMechanismSPtr = std::shared_ptr<AddRemoveReplicaScalingMechanism>;

        struct AddRemoveReplicaScalingMechanism : public AutoScalingMechanism
        {
        public:
            AddRemoveReplicaScalingMechanism();

            AddRemoveReplicaScalingMechanism(
                int minCount,
                int maxCount,
                int scaleIncrement);

            DEFAULT_MOVE_ASSIGNMENT(AddRemoveReplicaScalingMechanism)
            DEFAULT_MOVE_CONSTRUCTOR(AddRemoveReplicaScalingMechanism)
            DEFAULT_COPY_ASSIGNMENT(AddRemoveReplicaScalingMechanism)
            DEFAULT_COPY_CONSTRUCTOR(AddRemoveReplicaScalingMechanism)

            virtual ~AddRemoveReplicaScalingMechanism() = default;

            virtual bool Equals(AutoScalingMechanismSPtr const & other, bool ignoreDynamicContent) const;

            __declspec(property(get = get_MinCount)) int MinCount;
            int get_MinCount() const { return minCount_; }

            __declspec(property(get = get_MaxCount)) int MaxCount;
            int get_MaxCount() const { return maxCount_; }

            __declspec(property(get = get_ScaleIncrement)) int ScaleIncrement;
            int get_ScaleIncrement() const { return scaleIncrement_; }

            void JsonProperties(Common::JsonFields & fields) override
            {
                fields.Reflect(*this, json_fields);
            }

            virtual Common::ErrorCode Validate() const;

            FABRIC_FIELDS_03(minCount_, maxCount_, scaleIncrement_);
        private:
            int minCount_;
            int maxCount_;
            int scaleIncrement_;

        public:
            static constexpr auto json_fields = std::tuple_cat(AutoScalingMechanism::json_base_fields, std::tuple{
                "minCount", Common::JsonWireMember<&AddRemoveReplicaScalingMechanism::minCount_>{},
                "maxCount", Common::JsonWireMember<&AddRemoveReplicaScalingMechanism::maxCount_>{},
                "scaleIncrement", Common::JsonWireMember<&AddRemoveReplicaScalingMechanism::scaleIncrement_>{}});
        };
    }
}