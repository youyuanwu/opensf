// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TestableService
{
    // This is how the POST request body in JSON looks like
    // {
    // 	 "Operation": "CheckWorkStatus"
    // }

    class ClientRequest : public Common::IFabricJsonSerializable
    {
    public:

        ClientRequest()
        {
        }

        void WriteTo(Common::TextWriter& w, Common::FormatOptions const &) const
        {
            w.Write(ToString());
        }

        _declspec(property(get = get_operation)) ClientOperationEnum::Enum Operation;
        ClientOperationEnum::Enum get_operation() const
        {
            return op_;
        }

        std::wstring ToString() const
        {
            using namespace ClientOperationEnum;

            switch (op_)
            {
                case DoWork: {
                    return L"DoWork";
                }
                case CheckWorkStatus: {
                    return L"CheckWorkStatus";
                }
                case GetProgress: {
                    return L"GetProgress";
                }
                default: {
                    return L"";
                }
            }
        }

        void JsonProperties(Common::JsonFields & fields) override
        {
            fields.Enum(L"Operation", op_);
        }

    private:
        ClientOperationEnum::Enum op_;
    };
}
