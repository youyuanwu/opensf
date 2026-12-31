// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include <cstdint>

import std;
import opensf.data.tstore;

using namespace Data::TStore;

const std::byte Constants::BadFood[Constants::BadFoodLength] = {
    std::byte{0x0B}, std::byte{0xAD}, std::byte{0xF0}, std::byte{0x0D} };

const std::int64_t Constants::ZeroLsn;
