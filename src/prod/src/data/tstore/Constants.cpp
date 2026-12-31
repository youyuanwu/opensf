// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cstdint>

import std;
import opensf.data.tstore;

using namespace Data::TStore;

const unsigned char Constants::BadFood[Constants::BadFoodLength] = { 0x0B, 0xAD, 0xF0, 0x0D };

const std::int64_t Constants::ZeroLsn;
