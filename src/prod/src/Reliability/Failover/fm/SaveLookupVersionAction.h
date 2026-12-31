// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    namespace FailoverManagerComponent
    {
        class SaveLookupVersionAction : public StateMachineAction
        {
            DENY_COPY(SaveLookupVersionAction);

        public:
            SaveLookupVersionAction(std::int64_t lookupVersion_);

            int OnPerformAction(FailoverManager& failoverManager);

            void WriteTo(Common::TextWriter& w, Common::FormatOptions const&) const;
            void WriteToEtw(std::uint16_t contextSequenceId) const;

        private:
            std::int64_t lookupVersion_;

        };
    }
}
