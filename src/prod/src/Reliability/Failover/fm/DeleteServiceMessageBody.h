// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Reliability
{
    class DeleteServiceMessageBody : public BasicFailoverRequestMessageBody
    {
    public:
        DeleteServiceMessageBody()
            : isForce_(false)
            , instanceId_(0)
        {
        }

        DeleteServiceMessageBody(
            std::wstring const & serviceName,
            bool const isForce,
            std::uint64_t instanceId)
            : BasicFailoverRequestMessageBody(serviceName)
            , isForce_(isForce)
            , instanceId_(instanceId)
        {
        }

        __declspec (property(get=get_InstanceId)) std::uint64_t InstanceId;
        __declspec (property(get=get_IsForce)) bool IsForce;

        std::uint64_t get_InstanceId() const { return instanceId_; }
        bool get_IsForce() const { return isForce_; }

        void WriteTo(Common::TextWriter& w, Common::FormatOptions const&) const
        {
            w.Write("{0}, IsForce {1} ({2})", this->Value, isForce_, instanceId_);
        }

        FABRIC_FIELDS_02(instanceId_, isForce_);

    private:
        std::uint64_t instanceId_;
        bool isForce_;
    };
}

