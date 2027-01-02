// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Naming
{
    class NamedRepartitionDescription : public RepartitionDescription
    {
        DEFAULT_COPY_CONSTRUCTOR(NamedRepartitionDescription)
        DEFAULT_COPY_ASSIGNMENT(NamedRepartitionDescription)
        
    public:
        NamedRepartitionDescription();
        NamedRepartitionDescription(std::vector<std::wstring> && toAdd, std::vector<std::wstring> && toRemove);
        NamedRepartitionDescription(std::vector<std::wstring> const & toAdd, std::vector<std::wstring> const & toRemove);
        NamedRepartitionDescription(NamedRepartitionDescription &&);

        __declspec(property(get=get_NamesToAdd)) std::vector<std::wstring> const & NamesToAdd;
        std::vector<std::wstring> const & get_NamesToAdd() const { return namesToAdd_; }

        __declspec(property(get=get_NamesToRemove)) std::vector<std::wstring> const & NamesToRemove;
        std::vector<std::wstring> const & get_NamesToRemove() const { return namesToRemove_; }

        void WriteTo(/* [in] */ Common::TextWriter& writer, Common::FormatOptions const&) const override;

        FABRIC_FIELDS_02(
            namesToAdd_,
            namesToRemove_);

        void JsonProperties(Common::JsonFields & fields) override
        {
            __super::JsonProperties(fields);
            fields.Field(ServiceModel::Constants::NamesToAdd, namesToAdd_);
            fields.Field(ServiceModel::Constants::NamesToRemove, namesToRemove_);
        }

    protected:

        void OnWriteToEtw(std::uint16_t contextSequenceId) const override;

    private:
        std::vector<std::wstring> namesToAdd_;
        std::vector<std::wstring> namesToRemove_;
    };
}
