// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <cstdint>

namespace Hosting2
{

    class ConfigureSMBShareRequest : public Serialization::FabricSerializable
    {
    public:
        ConfigureSMBShareRequest();
        ConfigureSMBShareRequest(
            std::vector<std::wstring> const & sids,
            std::uint32_t accessMask,
            std::wstring const & localFullPath,
            std::wstring const & shareName,
            std::int64_t timeoutTicks);

        __declspec(property(get = get_Sids)) std::vector<std::wstring> const & Sids;
        std::vector<std::wstring> const & get_Sids() const { return sids_; }

        __declspec(property(get = get_AccessMask)) std::uint32_t AccessMask;
        std::uint32_t get_AccessMask() const { return accessMask_; }

        __declspec(property(get = get_LocalFullPath)) std::wstring const & LocalFullPath;
        std::wstring const & get_LocalFullPath() const { return localFullPath_; }

        __declspec(property(get = get_ShareName)) std::wstring const & ShareName;
        std::wstring const & get_ShareName() const { return shareName_; }

        __declspec(property(get = get_TimeoutTicks)) std::int64_t TimeoutInTicks;
        std::int64_t get_TimeoutTicks() const { return ticks_; }

        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_05(sids_, accessMask_, localFullPath_, shareName_, ticks_);

    private:
        std::vector<std::wstring> sids_;
        std::uint32_t accessMask_;
        std::wstring localFullPath_;
        std::wstring shareName_;
        std::int64_t ticks_;
    };
}
