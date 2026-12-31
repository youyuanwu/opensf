#include "SharedLogSettings.h"
#include "SharedLogSettingsTypes.h"
#include "Common/BoundedString.h"

import std;
import opensf.common.tracing;
import opensf.win32.errors;

namespace KtlLogger
{
    Common::ErrorCode SharedLogSettings::FromServiceModel(TxnReplicator::KtlLoggerSharedLogSettings const & settings)
    {
        if (!Common::CopyToFixedBuffer(settings_->Path, settings.ContainerPath.c_str()))
        {
            auto const hr = opensf::win32::FromWin32(opensf::win32::InsufficientBuffer);
            Trace.WriteWarning("SharedLogSettings", "Copy container path '{0}' failed: {1}", settings.ContainerPath, hr);
            return Common::ErrorCode::FromHResult(hr);
        }

        settings_->DiskId = KGuid(Common::Guid(Constants::NullGuidString).AsGUID());

        Common::Guid containerId;
        if (!Common::Guid::TryParse(settings.ContainerId, containerId))
        {
            Trace.WriteWarning("SharedLogSettings", "Failed to parse '{0}' as GUID", settings.ContainerId);
            return Common::ErrorCodeValue::OperationFailed;
        }

        settings_->LogContainerId = KGuid(containerId.AsGUID());
        settings_->LogSize = static_cast<std::int64_t>(settings.LogSize);
        settings_->MaximumNumberStreams = settings.MaximumNumberStreams;
        settings_->MaximumRecordSize = settings.MaximumRecordSize;
        settings_->Flags = settings.CreateFlags;
        return Common::ErrorCodeValue::Success;
    }

    void SharedLogSettings::WriteTo(Common::TextWriter & w, Common::FormatOptions const &) const
    {
        w.Write("SharedLogSettings= { ");
        w.Write("Path = {0} ", settings_->Path);
        w.Write("DiskId = {0} ", Common::Guid(settings_->DiskId));
        w.Write("LogContainerId = {0} ", Common::Guid(settings_->LogContainerId.GetReference()));
        w.Write("LogSize = {0} ", settings_->LogSize);
        w.Write("MaximumNumberStream = {0} ", settings_->MaximumNumberStreams);
        w.Write("MaximumRecordSize = {0} ", settings_->MaximumRecordSize);
        w.Write("Flags = {0} ", settings_->Flags);
        w.Write("}");
    }
}
