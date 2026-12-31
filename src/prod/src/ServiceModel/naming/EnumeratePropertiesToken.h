// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Naming
{
    class EnumeratePropertiesToken 
        : public Serialization::FabricSerializable
        , public Common::ISizeEstimator
    {
    public:
        EnumeratePropertiesToken();

        EnumeratePropertiesToken(
            std::wstring const & lastEnumeratedPropertyName,
            std::int64_t propertiesVersion);

        static Common::ErrorCode Create(std::wstring const & escapedToken, /* [out] */ EnumeratePropertiesToken & token);

        __declspec(property(get=get_PropertyName)) std::wstring const & LastEnumeratedPropertyName;
        std::wstring const & get_PropertyName() const { return lastEnumeratedPropertyName_; }

        __declspec(property(get=get_PropertiesVersion)) std::int64_t PropertiesVersion;
        std::int64_t get_PropertiesVersion() const { return propertiesVersion_; }

        __declspec(property(get=get_IsValid)) bool IsValid;
        bool get_IsValid() const { return isValid_; }

        Common::ErrorCode ToEscapedString(/* [out] */ std::wstring & escapedToken) const;

        FABRIC_FIELDS_03(lastEnumeratedPropertyName_, propertiesVersion_, isValid_);

        void WriteTo(/* [in] */ Common::TextWriter & w, Common::FormatOptions const &) const;

        BEGIN_DYNAMIC_SIZE_ESTIMATION()
            DYNAMIC_SIZE_ESTIMATION_MEMBER(lastEnumeratedPropertyName_)
        END_DYNAMIC_SIZE_ESTIMATION()

    private:
        static std::wstring const Delimiter;

        std::wstring lastEnumeratedPropertyName_;
        std::int64_t propertiesVersion_;
        bool isValid_;
    };
}
