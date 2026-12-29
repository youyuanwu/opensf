// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include <vector>

namespace Serialization
{
    class FabricSerializable : public IFabricSerializable, public KObject<FabricSerializable>
    {
    public:

        FabricSerializable();

        virtual ~FabricSerializable();

        FabricSerializable(FabricSerializable const & serializable);

        FabricSerializable(FabricSerializable && serializable);

        FabricSerializable & operator=(FabricSerializable && serializable);

        FabricSerializable & operator=(FabricSerializable  const & serializable);

        bool operator==(FabricSerializable const & serializable) const;

        virtual NTSTATUS GetTypeInformation(FabricTypeInformation & typeInformation) const;

        virtual NTSTATUS Write(IFabricSerializableStream * stream);

        virtual NTSTATUS Read(IFabricSerializableStream * stream);

        virtual NTSTATUS GetUnknownData(ULONG scope, FabricIOBuffer & data);

        virtual NTSTATUS SetUnknownData(ULONG scope, FabricIOBuffer buffer);

        virtual void ClearUnknownData()
        {
            unknownScopeData_.reset();
        }

    private:

        using Scopes = std::vector<std::vector<UCHAR>>;
        std::unique_ptr<Scopes> unknownScopeData_;
    };
}
