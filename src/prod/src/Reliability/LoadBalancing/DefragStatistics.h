// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    namespace LoadBalancingComponent
    {
        class Snapshot;

        class DefragStatistics
        {
        public:
            DefragStatistics();

            // Updates loads and configuration parameters
            void Update(Snapshot const&);

            void Clear();

            __declspec(property(get = get_BalancingMetricsCount)) std::uint64_t BalancingMetricsCount;
            std::uint64_t get_BalancingMetricsCount() const { return balancingMetricsCount_; }

            __declspec(property(get = get_BalancingReservationMetricsCount)) std::uint64_t BalancingReservationMetricsCount;
            std::uint64_t get_BalancingReservationMetricsCount() const { return balancingReservationMetricsCount_; }

            __declspec(property(get = get_ReservationMetricsCount)) std::uint64_t ReservationMetricsCount;
            std::uint64_t get_ReservationMetricsCount() const { return reservationMetricsCount_; }

            __declspec(property(get = get_PackReservationMetricsCount)) std::uint64_t PackReservationMetricsCount;
            std::uint64_t get_PackReservationMetricsCount() const { return packReservationMetricsCount_; }

            __declspec(property(get = get_DefragMetricsCount)) std::uint64_t DefragMetricsCount;
            std::uint64_t get_DefragMetricsCount() const { return defragMetricsCount_; }

            __declspec(property(get = get_OtherMetricsCount)) std::uint64_t OtherMetricsCount;
            std::uint64_t get_OtherMetricsCount() const { return otherMetricsCount_; }

            static std::string AddField(Common::TraceEvent & traceEvent, std::string const & name);

            void FillEventData(Common::TraceEventContext & context) const;
            void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;

        private:
            std::uint64_t balancingMetricsCount_;
            std::uint64_t balancingReservationMetricsCount_;
            std::uint64_t reservationMetricsCount_;
            std::uint64_t packReservationMetricsCount_;
            std::uint64_t defragMetricsCount_;
            std::uint64_t otherMetricsCount_;
        };
    }
}
