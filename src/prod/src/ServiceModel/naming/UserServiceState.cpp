// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceModel/naming/UserServiceState.h"

import opensf.common.formatting;

namespace Naming
{
    namespace UserServiceState
    {
        bool IsDeleting(Enum const & value)
        {
            return value == Enum::Deleting || value == Enum::ForceDeleting;
        }

        void WriteToTextWriter(Common::TextWriter & w, Enum const & e)
        {
            Common::WriteEnum(w, e);
        }
    }
}
