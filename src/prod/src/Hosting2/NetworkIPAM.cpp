// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Common/StringLiteral.h"

module opensf.hosting.nat;

import std;

using namespace Hosting2;

Common::WStringLiteral const NetworkIPAM::Config(L"Config");

NetworkIPAM::NetworkIPAM()
{
}

NetworkIPAM::NetworkIPAM(
    std::vector<Hosting2::NetworkIPAMConfig> ipamConfig) :
    ipamConfig_(ipamConfig)
{
}
