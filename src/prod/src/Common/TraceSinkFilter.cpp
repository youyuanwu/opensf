// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/TraceSinkFilter.h"

#include <memory>
#include <string>
#include <utility>
#include "Common/LogLevel.h"
#include "Common/StringLiteral.h"
#include "Common/TraceFilterDescription.h"
#include "Common/TraceTaskCodes.h"

using namespace std;

namespace Common
{
    TraceSinkFilter::TraceSinkFilter()
        :   defaultLevel_(LogLevel::Info),
            defaultSamplingRatio_(0)
    {
    }

    void TraceSinkFilter::AddFilter(TraceTaskCodes::Enum taskId, std::string const & eventName, LogLevel::Enum level, int samplingRatio)
    {
        auto filter = std::make_unique<TraceFilterDescription>(taskId, eventName, level, samplingRatio);

        for (auto it = filters_.begin(); it != filters_.end(); ++it)
        {
            if ((*it)->Matches(taskId, eventName))
            {
                *it = std::move(filter);
                return;
            }
        }

        filters_.push_back(std::move(filter));
    }

    void TraceSinkFilter::ClearFilters()
    {
        filters_.clear();
    }

    bool TraceSinkFilter::StaticCheck(LogLevel::Enum level, TraceTaskCodes::Enum taskId, StringLiteral eventName, int & samplingRatio) const
    {
        int result = -1;
        bool enable = (level <= defaultLevel_);
        samplingRatio = defaultSamplingRatio_;

        for (unique_ptr<TraceFilterDescription> const & filter:filters_)
        {
            int rank = filter->StaticCheck(taskId, eventName);
            if (rank > result)
            {
                enable = (level <= filter->GetLevel());
                samplingRatio = filter->GetSamplingRatio();
                result = rank;
            }
        }

        return enable;
    }
}
