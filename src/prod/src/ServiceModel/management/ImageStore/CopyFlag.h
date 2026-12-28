// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/Serializable.h"
#include "Common/macro.h"
#include "ServiceModel/InternalFabricTypes.h"
#include "ServiceModel/management/ImageStore/CopyFlagEnum.h"

namespace Management
{
    namespace ImageStore
    {
        namespace CopyFlag
        {
            Enum FromPublicApi(FABRIC_IMAGE_STORE_COPY_FLAG);
            FABRIC_IMAGE_STORE_COPY_FLAG ToPublicApi(Enum const &);

            BEGIN_DECLARE_ENUM_JSON_SERIALIZER(Enum)
                ADD_ENUM_VALUE(Invalid)
                ADD_ENUM_VALUE(Echo)
                ADD_ENUM_VALUE(Overwrite)
            END_DECLARE_ENUM_SERIALIZER()
        }
    }
}
