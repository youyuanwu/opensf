//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#include "Transport/ComponentImports.h"
import opensf.servicemodel.naming;
import opensf.servicemodel.upgrades;
import opensf.servicemodel.manifest;
import opensf.servicemodel.modelv2;
#include "ClusterMessageDeclarations.h"

import std;
import opensf.common.tracing;

using namespace std;
using namespace Common;
using namespace Transport;
using namespace ClientServerTransport;

GlobalWString VolumeOperationTcpMessage::CreateVolumeAction = make_global<wstring>(L"CreateVolumeAction");
GlobalWString VolumeOperationTcpMessage::DeleteVolumeAction = make_global<wstring>(L"DeleteVolumeAction");

const Actor::Enum VolumeOperationTcpMessage::actor_ = Actor::CM;
