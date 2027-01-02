// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <tuple>

namespace Naming
{
    class PropertyBatchDescription
    {
    public:
        PropertyBatchDescription()
            : operations_()
        {
        }

        explicit PropertyBatchDescription(std::vector<PropertyBatchOperationDescriptionSPtr> && operations)
            : operations_(std::move(operations))
        {
        }

        virtual ~PropertyBatchDescription() {};

        Common::ErrorCode Verify()
        {
            for (auto operation : operations_)
            {
                auto error = operation->Verify();
                if (!error.IsSuccess())
                {
                    return error;
                }
            }
            return Common::ErrorCode::Success();
        }
        
        __declspec(property(get=get_Operations)) std::vector<PropertyBatchOperationDescriptionSPtr> const & Operations;
        std::vector<PropertyBatchOperationDescriptionSPtr> const & get_Operations() const { return operations_; }

        std::vector<PropertyBatchOperationDescriptionSPtr> && TakeOperations() { return std::move(operations_); }

    private:
        std::vector<PropertyBatchOperationDescriptionSPtr> operations_;

    public:
        static constexpr auto json_fields = std::tuple{
            "Operations", Common::JsonWireMember<&PropertyBatchDescription::operations_>{}};
    };
}
