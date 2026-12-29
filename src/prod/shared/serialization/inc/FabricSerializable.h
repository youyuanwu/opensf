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

        FabricSerializable(__in FabricSerializable const & serializable);

        FabricSerializable(__in FabricSerializable && serializable);

        FabricSerializable & operator=(__in FabricSerializable && serializable);

        FabricSerializable & operator=(__in FabricSerializable  const & serializable);

        bool operator==(__in FabricSerializable const & serializable) const;

        virtual NTSTATUS GetTypeInformation(__out FabricTypeInformation & typeInformation) const;

        virtual NTSTATUS Write(__in IFabricSerializableStream * stream);

        virtual NTSTATUS Read(__in IFabricSerializableStream * stream);

        virtual NTSTATUS GetUnknownData(__in ULONG scope, __out FabricIOBuffer & data);

        virtual NTSTATUS SetUnknownData(__in ULONG scope, __in FabricIOBuffer buffer);

        virtual void ClearUnknownData()
        {
            unknownScopeData_.reset();
        }

    private:

        using Scopes = std::vector<std::vector<UCHAR>>;
        std::unique_ptr<Scopes> unknownScopeData_;
    };
}
