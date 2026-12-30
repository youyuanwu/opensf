// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace TxnReplicator
{
    class Epoch final
    {
    public:

        Epoch();

        Epoch(
            /* [in] */ std::int64_t dataLossVersion,
            /* [in] */ std::int64_t configurationVersion);

        Epoch(
            /* [in] */ FABRIC_EPOCH epoch);

        __declspec(property(get = get_ConfigurationVersion, put = set_ConfigurationVersion)) std::int64_t ConfigurationVersion;
        __declspec(property(get = get_DataLossVersion, put = set_DataLossVersion)) std::int64_t DataLossVersion;

        std::int64_t const get_ConfigurationVersion() const;
        void set_ConfigurationVersion(std::int64_t value);

        std::int64_t const get_DataLossVersion() const;
        void set_DataLossVersion(std::int64_t value);

        bool IsInvalid() const;
        bool IsValid() const;
        FABRIC_EPOCH GetFabricEpoch() const;

        bool operator==(Epoch const & other) const;
        bool operator>(Epoch const & other) const;
        bool operator<(Epoch const & other) const;
        bool operator>=(Epoch const & other) const;
        bool operator<=(Epoch const & other) const;
        bool operator!=(Epoch const & other) const;

        static Epoch const & InvalidEpoch();

        static Epoch const & ZeroEpoch();

    public: // Tracing
        void WriteTo(
            /* [in] */ Common::TextWriter& w,
            /* [in] */ Common::FormatOptions const&) const;

        static std::string AddField(Common::TraceEvent & traceEvent, std::string const & name);
        void FillEventData(Common::TraceEventContext & context) const;

    private:

        static const Epoch InvalidEpochValue;
        static const Epoch ZeroEpochValue;
        std::int64_t configurationVersion_;
        std::int64_t dataLossVersion_;
    };
}
