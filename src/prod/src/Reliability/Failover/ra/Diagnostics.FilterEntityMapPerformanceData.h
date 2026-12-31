// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    namespace ReconfigurationAgentComponent
    {
        namespace Diagnostics
        {
            class FilterEntityMapPerformanceData
            {
            public:
                FilterEntityMapPerformanceData(Infrastructure::IClockSPtr const & clock) : 
                    clock_(clock),
                    mapItemCount_(0),
                    filteredItemCount_(0)
                {
                }

                __declspec(property(get = get_SnapshotDuration)) Common::TimeSpan SnapshotDuration;
                Common::TimeSpan get_SnapshotDuration() const { return snapshotDuration_;}

                __declspec(property(get = get_MapItemCount)) std::int64_t MapItemCount;
                std::int64_t get_MapItemCount() const { return mapItemCount_; }

                __declspec(property(get = get_FilterDuration)) Common::TimeSpan FilterDuration;
                Common::TimeSpan get_FilterDuration() const { return filterDuration_; }

                __declspec(property(get = get_FilteredItemCount)) std::int64_t FilteredItemCount;
                std::int64_t get_FilteredItemCount() const { return filteredItemCount_; }

                void OnStarted()
                {
                    startTime_ = clock_->Now();
                }

                void OnSnapshotComplete(size_t itemCount)
                {
                    auto now = clock_->Now();
                    snapshotDuration_ = now - startTime_;
                    mapItemCount_ = static_cast<std::int64_t>(itemCount);
                    startTime_ = now;
                }

                void OnFilterComplete(size_t filterCount)
                {
                    filterDuration_ = clock_->Now() - startTime_;
                    filteredItemCount_ = static_cast<std::int64_t>(filterCount);
                }

                static std::string AddField(Common::TraceEvent & traceEvent, std::string const &)
                {
                    size_t index = 0;
                    traceEvent.AddEventField<double>("snapShotDurationMs", index);
                    traceEvent.AddEventField<std::int64_t>("mapItemCount", index);
                    traceEvent.AddEventField<double>("filterDurationMs", index);
                    traceEvent.AddEventField<std::int64_t>("filteredItemCount", index);

                    return "Snapshot Duration: {0}ms. Map Item Count: {1}. Filter Duration: {2}ms. Filtered Item Count: {3}.";
                }

                void FillEventData(Common::TraceEventContext & context) const
                {
                    context.WriteCopy<double>(snapshotDuration_.TotalMillisecondsAsDouble());
                    context.Write<std::int64_t>(mapItemCount_);
                    context.WriteCopy<double>(filterDuration_.TotalMillisecondsAsDouble());
                    context.Write<std::int64_t>(filteredItemCount_);
                }

                void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
                {
                    auto msg = Common::wformatString(
                        "Snapshot Duration: {0}ms. Map Item Count: {1}. Filter Duration: {2}ms. Filtered Item Count: {3}.",
                        snapshotDuration_.TotalMillisecondsAsDouble(),
                        mapItemCount_,
                        filterDuration_.TotalMillisecondsAsDouble(),
                        filteredItemCount_);

                    w << msg;
                }

            private:
                Infrastructure::IClockSPtr clock_;
                Common::StopwatchTime startTime_;
                Common::TimeSpan snapshotDuration_;
                std::int64_t mapItemCount_;
                Common::TimeSpan filterDuration_;
                std::int64_t filteredItemCount_;
            };
        }
    }
}



