// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>
#include <tuple>

namespace Naming
{
    class PropertyBatchInfo
    {
    public:
        PropertyBatchInfo();

        PropertyBatchInfo(NamePropertyOperationBatchResult && batchResult);

        ~PropertyBatchInfo();

        __declspec(property(get=get_Kind)) PropertyBatchInfoType::Enum const & Kind;
        __declspec(property(get=get_ErrorMessage)) std::wstring const & ErrorMessage;
        __declspec(property(get=get_OperationIndex)) std::uint32_t const & OperationIndex;
        __declspec(property(get=get_Properties)) std::map<std::wstring, PropertyInfo> const & Properties;

        PropertyBatchInfoType::Enum const & get_Kind() const { return kind_; }
        std::wstring const & get_ErrorMessage() const { return errorMessage_; }
        std::uint32_t const & get_OperationIndex() const { return operationIndex_; }
        std::map<std::wstring, PropertyInfo> const & get_Properties() const { return properties_; }

    private:
        PropertyBatchInfoType::Enum kind_;
        std::wstring errorMessage_;
        std::uint32_t operationIndex_;
        std::map<std::wstring, PropertyInfo> properties_;

    public:
        static constexpr auto json_fields = std::tuple{
            "Kind", Common::JsonWireMember<&PropertyBatchInfo::kind_>{},
            "ErrorMessage", Common::JsonConditionalMember<&PropertyBatchInfo::errorMessage_,
                [](auto const & model) { return model.kind_ == PropertyBatchInfoType::Failed; }>{},
            "OperationIndex", Common::JsonConditionalMember<&PropertyBatchInfo::operationIndex_,
                [](auto const & model) { return model.kind_ == PropertyBatchInfoType::Failed; }>{},
            "Properties", Common::JsonSimpleMapMember<&PropertyBatchInfo::properties_,
                [](auto const & model) { return model.kind_ == PropertyBatchInfoType::Successful; }>{}};
    };

}
