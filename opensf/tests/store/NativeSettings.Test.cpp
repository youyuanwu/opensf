#include "Store/KeyValueReplicaTypes.h"
#include "Store/OperationBuffers.h"

import std;
import boost.ut;

namespace
{
    using namespace boost::ut;

    const suite<"NativeStoreSettings"> tests = []
    {
        "NativeStoreSettings/OperationBufferSizeLimits"_test = []
        {
            std::uint8_t byte = 0;
            FABRIC_OPERATION_DATA_BUFFER segments[]{{UINT32_MAX - 1, &byte}, {0, nullptr}, {1, &byte}};
            std::vector<Serialization::FabricIOBuffer> buffers;
            std::uint32_t size = 0;
            expect(Store::CollectOperationBuffers(segments, 3, buffers, size).IsSuccess()) << fatal;
            expect(size == UINT32_MAX && buffers.size() == 3) << fatal;
            expect(buffers[0].buffer == reinterpret_cast<std::byte *>(&byte) && buffers[1].length == 0 && buffers[2].length == 1);

            segments[2].BufferSize = 2;
            auto error = Store::CollectOperationBuffers(segments, 3, buffers, size);
            expect(error.IsWin32Error(opensf::win32::ArithmeticOverflow));
            expect(size == 0 && buffers.empty());
            expect(Store::CollectOperationBuffers(nullptr, 1, buffers, size).IsError(Common::ErrorCodeValue::ArgumentNull));
            segments[0].Buffer = nullptr;
            expect(Store::CollectOperationBuffers(segments, 1, buffers, size).IsError(Common::ErrorCodeValue::ArgumentNull));
        };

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
