// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

#include "ServiceModel/UpgradeTypeEnum.h"
#include "Common/EnumTrace.h"
#include "Common/Serializable.h"
#include "Common/macro.h"

namespace ServiceModel
{
    namespace UpgradeType
    {
        DECLARE_ENUM_STRUCTURED_TRACE( UpgradeType )

        BEGIN_DECLARE_ENUM_JSON_SERIALIZER(Enum)
            ADD_ENUM_VALUE(Invalid)
            ADD_ENUM_VALUE(Rolling)
            ADD_ENUM_VALUE(Rolling_ForceRestart)
            ADD_ENUM_VALUE(Rolling_NotificationOnly)
            ADD_ENUM_VALUE(LastValidEnum)
        END_DECLARE_ENUM_SERIALIZER()
    };
}
