// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.error;
import opensf.common.formatting;
import opensf.hosting.ipc;

using namespace std;
using namespace Common;
using namespace Hosting2;

CodePackageEventNotificationReply::CodePackageEventNotificationReply()
    : errorCode_()
{
}

CodePackageEventNotificationReply::CodePackageEventNotificationReply(
    ErrorCode const & errorCode)
    : errorCode_(errorCode)
{
}

void CodePackageEventNotificationReply::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w.Write("CodePackageEventNotificationReply { ");
    w.Write("ErrorCode = {0}", Error);
    w.Write("}");
}
