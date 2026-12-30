// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

namespace ServiceModel
{
    class CodePackageEntryPointStatistics 
        : public Serialization::FabricSerializable
        , public Common::IFabricJsonSerializable
    {
    public:
        CodePackageEntryPointStatistics();

        void ToPublicApi(
            /* [in] */ Common::ScopedHeap & heap,
            /* [out] */ FABRIC_CODE_PACKAGE_ENTRY_POINT_STATISTICS & publicCodePackageEntryPointStatistics) const;

        
        void WriteTo(Common::TextWriter&, Common::FormatOptions const &) const;
        std::wstring ToString() const;

        Common::ErrorCode FromPublicApi(/* [in] */ FABRIC_CODE_PACKAGE_ENTRY_POINT_STATISTICS const & publicCodePackageEntryPointStatistics);

        BEGIN_JSON_SERIALIZABLE_PROPERTIES()
            SERIALIZABLE_PROPERTY(Constants::LastExitCode, LastExitCode)
            SERIALIZABLE_PROPERTY(Constants::LastActivationTime, LastExitTime)
            SERIALIZABLE_PROPERTY(Constants::LastExitTime, LastActivationTime)
            SERIALIZABLE_PROPERTY(Constants::LastSuccessfulActivationTime, LastSuccessfulActivationTime)
            SERIALIZABLE_PROPERTY(Constants::LastSuccessfulExitTime, LastSuccessfulExitTime)
            SERIALIZABLE_PROPERTY(Constants::ActivationFailureCount, ActivationFailureCount)
            SERIALIZABLE_PROPERTY(Constants::ContinuousActivationFailureCount, ContinuousActivationFailureCount)
            SERIALIZABLE_PROPERTY(Constants::ExitFailureCount, ExitFailureCount)
            SERIALIZABLE_PROPERTY(Constants::ContinuousExitFailureCount, ContinuousExitFailureCount)
            SERIALIZABLE_PROPERTY(Constants::ActivationCount, ActivationCount)
            SERIALIZABLE_PROPERTY(Constants::ExitCount, ExitCount)
        END_JSON_SERIALIZABLE_PROPERTIES()

        FABRIC_FIELDS_11(LastExitCode, LastActivationTime, LastExitTime, LastSuccessfulActivationTime, LastSuccessfulExitTime, ActivationFailureCount, ContinuousActivationFailureCount, ExitFailureCount, ContinuousExitFailureCount, ActivationCount, ExitCount)

    public:
        Common::Win32ULong LastExitCode;
        Common::DateTime LastActivationTime;
        Common::DateTime LastExitTime;
        Common::DateTime LastSuccessfulActivationTime;
        Common::DateTime LastSuccessfulExitTime;
        Common::Win32ULong ActivationFailureCount;
        Common::Win32ULong ContinuousActivationFailureCount;
        Common::Win32ULong ExitFailureCount;
        Common::Win32ULong ContinuousExitFailureCount;
        Common::Win32ULong ActivationCount;
        Common::Win32ULong ExitCount;

    };
}
