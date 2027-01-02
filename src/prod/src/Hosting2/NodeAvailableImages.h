//----------------------------------------------------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//----------------------------------------------------------------------------------------------------------------------

#pragma once

namespace Hosting2
{
    class NodeAvailableImage : public Common::IFabricJsonSerializable
    {
    public:
        NodeAvailableImage() = default;
        ~NodeAvailableImage() = default;

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Field(NodeAvailableImage::RepoTagsParameter, AvailableImages_);
        }

    public:
        std::vector<std::wstring> AvailableImages_;

        static Common::WStringLiteral const RepoTagsParameter;
    };
}