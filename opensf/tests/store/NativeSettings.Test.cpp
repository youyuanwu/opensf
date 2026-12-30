#include "Store/KeyValueReplicaTypes.h"

import boost.ut;

namespace
{
    using namespace boost::ut;

    const suite<"NativeStoreSettings"> tests = []
    {
        "NativeStoreSettings/SharedLogRoundTrip"_test = []
        {
            KTLLOGGER_SHARED_LOG_SETTINGS log{};
            log.ContainerPath = L"/data/shared.log";
            log.ContainerId = L"15B07384-83C5-411D-9942-1655520C77C6";
            log.LogSize = 0x200000000LL;
            log.MaximumNumberStreams = 512;
            log.MaximumRecordSize = 65536;
            log.CreateFlags = 0x80000001u;

            FABRIC_KEY_VALUE_STORE_REPLICA_SETTINGS_V2 input{};
            input.WorkingDirectory = L"/data/replica";
            input.SharedLogSettings = &log;
            input.SecondaryNotificationMode = FABRIC_KEY_VALUE_STORE_NOTIFICATION_MODE_BLOCK_SECONDARY_ACK;
            Store::TSReplicatedStoreSettingsUPtr settings;
            expect(Store::TSReplicatedStoreSettings::FromPublicApi(input, settings).IsSuccess()) << fatal;

            Common::ScopedHeap heap;
            FABRIC_KEY_VALUE_STORE_REPLICA_SETTINGS_V2 output{};
            settings->ToPublicApi(heap, output);
            settings.reset();
            expect(output.SharedLogSettings != nullptr) << fatal;
            auto const & restored = *output.SharedLogSettings;
            expect(output.WorkingDirectory && std::wstring(output.WorkingDirectory) == input.WorkingDirectory);
            expect(output.SecondaryNotificationMode == input.SecondaryNotificationMode);
            expect(restored.ContainerPath && std::wstring(restored.ContainerPath) == log.ContainerPath);
            expect(restored.ContainerId && std::wstring(restored.ContainerId) == log.ContainerId);
            expect(restored.LogSize == log.LogSize);
            expect(restored.MaximumNumberStreams == log.MaximumNumberStreams);
            expect(restored.MaximumRecordSize == log.MaximumRecordSize);
            expect(restored.CreateFlags == log.CreateFlags);
        };

        "NativeStoreSettings/MissingSharedLog"_test = []
        {
            FABRIC_KEY_VALUE_STORE_REPLICA_SETTINGS_V2 input{};
            input.WorkingDirectory = L"/data/replica";
            Store::TSReplicatedStoreSettingsUPtr settings;
            auto error = Store::TSReplicatedStoreSettings::FromPublicApi(input, settings);
            expect(error.IsError(Common::ErrorCodeValue::ArgumentNull));
        };
    };
}
