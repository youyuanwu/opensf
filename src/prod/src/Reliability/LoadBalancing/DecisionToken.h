// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <set>
#include <vector>
#include "Common/Guid.h"
#include "Common/Random.h"
#include "ServiceModel/federation/NodeId.h"
#include "SchedulerStage.h"
#include "IConstraint.h"

namespace Reliability
{
    namespace LoadBalancingComponent
    {
        class DecisionToken
        {
            DENY_COPY(DecisionToken);

            Common::Guid decisionId_;

            // 0th Bit ClientAPICall
            // 1st Bit Skip
            // 2nd Bit NoneExpired
            // 3rd Bit Placement
            // 4th Bit Balancing
            // 9th Bit Constraint
            // 10th Bit Onwards, which Constraints
            std::int32_t reasonToken_;

        public:
            DecisionToken() : decisionId_(Common::Guid::NewGuid()), reasonToken_(0) {};
            DecisionToken(Common::Guid id, std::int32_t reason) : decisionId_(id), reasonToken_(reason) {};
            DecisionToken(DecisionToken && other) : decisionId_(std::move(other.decisionId_)), reasonToken_(std::move(other.reasonToken_)) {};

            __declspec (property(get=get_DecisionId)) Common::Guid DecisionId;
            Common::Guid get_DecisionId() const { return decisionId_; }

            __declspec (property(get=get_ReasonToken)) std::int32_t ReasonToken;
            std::int32_t get_ReasonToken() const { return reasonToken_; }

            void WriteToEtw(std::uint16_t contextSequenceId) const;

            void SetToken(Common::Guid const & id, SchedulerStage::Stage stage, std::vector<std::shared_ptr<IConstraintDiagnosticsData>> & data);

            bool CheckToken(SchedulerStage::Stage stage) const;

            bool CheckToken(SchedulerStage::Stage stage, IConstraint::Enum constraintType) const;

            SchedulerStage::Stage GetStage() const;

            std::wstring ToString() const;
        };

        void WriteToTextWriter(Common::TextWriter & w, DecisionToken const & val);
    }
}
