// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Serialization
{
    __interface IFabricSerializable
    {
        ktl::StatusCode Write(/* [in] */ IFabricSerializableStream * stream);

        ktl::StatusCode Read(/* [in] */ IFabricSerializableStream * stream);

        ktl::StatusCode GetTypeInformation(/* [out] */ FabricTypeInformation & typeInformation) const;

        ktl::StatusCode SetUnknownData(/* [in] */ std::uint32_t scope, /* [in] */ FabricIOBuffer buffer);

        ktl::StatusCode GetUnknownData(/* [in] */ std::uint32_t scope, /* [out] */ FabricIOBuffer & data);

        void ClearUnknownData();
    };
}
