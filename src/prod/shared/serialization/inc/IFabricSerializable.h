// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Serialization
{
    __interface IFabricSerializable
    {
        ktl::StatusCode Write(IFabricSerializableStream * stream);

        ktl::StatusCode Read(IFabricSerializableStream * stream);

        ktl::StatusCode GetTypeInformation(FabricTypeInformation & typeInformation) const;

        ktl::StatusCode SetUnknownData(std::uint32_t scope, FabricIOBuffer buffer);

        ktl::StatusCode GetUnknownData(std::uint32_t scope, FabricIOBuffer & data);

        void ClearUnknownData();
    };
}
