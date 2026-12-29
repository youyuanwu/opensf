// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include <memory>
#include "Common/FabricSerialization.h"
#include "Common/macro.h"
#include "ktllogger/sys/inc/ktllogger.h"

namespace Common { class ErrorCode; class TextWriter; class FormatOptions; }
namespace TxnReplicator { class KtlLoggerSharedLogSettings; }

template <> struct FabricSerializableTraits<RvdLogId>
{
    static const bool IsSerializable = true;

    static ktl::StatusCode FabricSerialize(FabricSerializationHelper * helper, RvdLogId & t)
    {
        return helper->Write(static_cast<opensf::guid&>(t.GetReference()));
    }

    static ktl::StatusCode FabricDeserialize(FabricSerializationHelper * helper, RvdLogId & t)
    {
        return helper->Read(static_cast<opensf::guid&>(t.GetReference()));
    }
};

namespace KtlLogger
{
    class SharedLogSettings : public Serialization::FabricSerializable
    {
        DENY_COPY(SharedLogSettings)

    private:

        template <int size>
        class WCharArrayWrapper
        {
        public:

            WCharArrayWrapper(opensf::utf16::code_unit (&path)[size])
                : path_(path)
            {
            }

            ktl::StatusCode FabricSerialize(FabricSerializationHelper * helper) const
            {
                return helper->WriteByteArray(path_, sizeof(path_));
            }

            ktl::StatusCode FabricDeserialize(FabricSerializationHelper * helper) const
            {
                return helper->ReadByteArray(path_, sizeof(path_));
            }

            opensf::utf16::code_unit (&path_)[size];
        };

        __declspec(property(get = get_PathWrapper)) KtlLogger::SharedLogSettings::WCharArrayWrapper<512> PathWrapper;
        KtlLogger::SharedLogSettings::WCharArrayWrapper<512> const get_PathWrapper() const { return KtlLogger::SharedLogSettings::WCharArrayWrapper<512>(settings_->Path); }

    public:

        SharedLogSettings()
            : settings_(std::make_unique<KtlLogManager::SharedLogContainerSettings>())
        {
        }

        SharedLogSettings(std::unique_ptr<KtlLogManager::SharedLogContainerSettings> settings)
            : settings_(std::move(settings))
        {
        }

        __declspec(property(get = get_Settings)) KtlLogManager::SharedLogContainerSettings const & Settings;
        KtlLogManager::SharedLogContainerSettings const & get_Settings() const { return *settings_; }

        Common::ErrorCode FromServiceModel(TxnReplicator::KtlLoggerSharedLogSettings const & settings);
        void WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const;

        FABRIC_FIELDS_07(
            this->PathWrapper,
            settings_->DiskId,
            settings_->LogContainerId,
            settings_->LogSize,
            settings_->MaximumNumberStreams,
            settings_->MaximumRecordSize,
            settings_->Flags);

    private:

        std::unique_ptr<KtlLogManager::SharedLogContainerSettings> settings_;
    };
}
