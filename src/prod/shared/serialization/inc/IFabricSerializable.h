// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace Serialization
{
    __interface IFabricSerializable
    {
        NTSTATUS Write(IFabricSerializableStream * stream);

        NTSTATUS Read(IFabricSerializableStream * stream);

        NTSTATUS GetTypeInformation(FabricTypeInformation & typeInformation) const;

        NTSTATUS SetUnknownData(ULONG scope, FabricIOBuffer buffer);

        NTSTATUS GetUnknownData(ULONG scope, FabricIOBuffer & data);

        void ClearUnknownData();
    };
}
