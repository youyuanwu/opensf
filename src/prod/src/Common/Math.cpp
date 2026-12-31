// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Math.h"

#include <cmath>

import std;

namespace Common
{
    double RoundTo(double number, int numberOfDecimalPlacesToPreserve)
    {
        double roundfactor = std::pow(10, numberOfDecimalPlacesToPreserve);
        return std::floor(number * roundfactor + 0.5) / roundfactor;
    }
}
