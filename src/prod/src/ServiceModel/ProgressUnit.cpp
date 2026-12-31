// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Atomics.h"

import std;
import opensf.servicemodel.storage;

namespace ServiceModel
{
    ProgressUnit::ProgressUnit(ServiceModel::ProgressUnitType::Enum itemType)
        : itemType_(itemType)
        , completedItems_(0)
        , totalItems_(0)
        , lastModifiedTimeInTicks_(Common::DateTime::get_Now().Ticks)
    {
    }

    void ProgressUnit::IncrementCompletedItems(std::size_t value)
    {
        completedItems_ += value;
        lastModifiedTimeInTicks_.store(Common::DateTime::get_Now().Ticks);
    }

    void ProgressUnit::IncrementTotalItems(std::size_t value)
    {
        totalItems_ += value;
        lastModifiedTimeInTicks_.store(Common::DateTime::get_Now().Ticks);
    }
}

