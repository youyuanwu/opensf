// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Common/EnumTrace.h"
#include "Common/EnumTraceMacros.h"
#include "Transport/TcpConnectionState.h"

import opensf.common.tracing;

namespace Transport
{
    namespace TcpConnectionState
    {
        void WriteToTextWriter(Common::TextWriter & w, Enum const & e)
        {
            switch (e)
            {
                case None: w << "None"; return;
                case Created: w << "Created"; return;
                case Connecting: w << "Connecting"; return;
                case Connected: w << "Connected"; return;
                case CloseDraining: w << "CloseDraining"; return;
                case Closed: w << "Closed"; return;
            }

            w << "TcpConnectionState(" << static_cast<int>(e) << ')';
        }

        ENUM_STRUCTURED_TRACE(TcpConnectionState, None, Closed);
    }
}
