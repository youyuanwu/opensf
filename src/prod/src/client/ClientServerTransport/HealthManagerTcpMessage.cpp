// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
import opensf.servicemodel.naming;
import opensf.servicemodel.health;
#include "HealthMessageDeclarations.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace ClientServerTransport;

GlobalWString HealthManagerTcpMessage::ReportHealthAction = make_global<std::wstring>(L"ReportHealth");
GlobalWString HealthManagerTcpMessage::GetSequenceStreamProgressAction = make_global<std::wstring>(L"GetSequenceStreamProgress");

const Transport::Actor::Enum HealthManagerTcpMessage::actor_ = Transport::Actor::HM;
