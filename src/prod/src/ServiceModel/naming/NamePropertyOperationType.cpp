// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "ServiceModel/naming/NamePropertyOperationType.h"

import opensf.common.formatting;

namespace Naming
{
    namespace NamePropertyOperationType
    {
        void WriteToTextWriter(Common::TextWriter & w, Enum const & e)
        {
            Common::WriteEnum(w, e);
        }
    }
}
