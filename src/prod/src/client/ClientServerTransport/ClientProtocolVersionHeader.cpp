// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/Global.h"
#include "Common/IntegerTypes.h"

import std;
import opensf.client.protocol;

using namespace Common;
using namespace ClientServerTransport;

const int64 ClientProtocolVersionHeader::CurrentMajorVersion;
const int64 ClientProtocolVersionHeader::CurrentMinorVersion;

Global<ClientProtocolVersionHeader> ClientProtocolVersionHeader::CurrentVersionHeader = make_global<ClientProtocolVersionHeader>(ClientProtocolVersionHeader::CurrentMajorVersion, ClientProtocolVersionHeader::CurrentMinorVersion);
Global<ClientProtocolVersionHeader> ClientProtocolVersionHeader::SingleFileUploadVersionHeader = make_global<ClientProtocolVersionHeader>(1, 1);