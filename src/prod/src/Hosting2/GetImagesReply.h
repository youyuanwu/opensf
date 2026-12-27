//------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//------------------------------------------------------------

#pragma once

namespace Hosting2
{
    class GetImagesReply : public Serialization::FabricSerializable
    {
    public:
        GetImagesReply();
        GetImagesReply(
            std::vector<std::wstring> const & images,
            Common::ErrorCode error);

        __declspec(property(get = get_Images)) std::vector<std::wstring> const & Images;
        std::vector<std::wstring> const & get_Images() const { return images_; }

        __declspec(property(get = get_Error)) Common::ErrorCode const & Error;
        Common::ErrorCode const & get_Error() const { return error_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_02(images_, error_);

    private:
        std::vector<std::wstring> images_;
        Common::ErrorCode error_;
    };
}