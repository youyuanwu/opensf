#include <cstdint>
#include "Transport/ComponentImports.h"
#include "Common/ComImports.h"
#include "Transport/Message.h"
#include "api/wrappers/FabricTransportMessageHeader.h"
#include "api/wrappers/ComFabricTransportMessage.h"
#include "api/wrappers/ComFabricServiceCommunicationMessage.h"

import std;
import boost.ut;

namespace
{
    Transport::MessageUPtr MakeMessage(std::vector<Common::const_buffer> const & buffers)
    {
        return std::make_unique<Transport::Message>(
            buffers, [](std::vector<Common::const_buffer> const &, void *) {}, nullptr);
    }

    boost::ut::suite<"MessageBuffers"> const tests = []
    {
        using namespace boost::ut;
        using namespace Api;

        "MessageBuffers/HeaderlessMessageKeepsBorrowedBody"_test = []
        {
            std::byte data[]{std::byte{1}, std::byte{2}, std::byte{3}};
            Common::ComPointer<IFabricTransportMessage> wrapper;
            expect(ComFabricTransportMessage::Create(
                MakeMessage({{data, sizeof(data)}}), wrapper.InitializationAddress()) == S_OK) << fatal;
            FABRIC_TRANSPORT_MESSAGE_BUFFER sentinel{};
            FABRIC_TRANSPORT_MESSAGE_BUFFER const * header = &sentinel;
            FABRIC_TRANSPORT_MESSAGE_BUFFER const * buffers = nullptr;
            ULONG count = 0;
            wrapper->GetHeaderAndBodyBuffer(&header, &count, &buffers);
            expect(header == nullptr);
            expect(count == 1u && buffers != nullptr);
            Transport::MessageUPtr result;
            expect(ComFabricTransportMessage::ToNativeTransportMessage(wrapper.GetRawPointer(), {}, result) == S_OK) << fatal;
            wrapper.Release();
            std::vector<Common::const_buffer> body;
            expect(result->GetBody(body)) << fatal;
            expect(body.size() == 1u) << fatal;
            expect(body[0].data() == data);
            expect(body[0].size() == sizeof(data));
        };

        "MessageBuffers/RejectOversizedBodyBeforeCopy"_test = []
        {
            // Only the descriptors are inspected; neither conversion should read the advertised bytes.
            std::byte data{};
            auto source = MakeMessage({{&data, UINT32_MAX}, {&data, 1}});
            Common::ComPointer<IFabricServiceCommunicationMessage> flattened;
            auto hr = ComFabricServiceCommunicationMessage::Create(source, flattened.InitializationAddress());
            expect(hr == opensf::win32::FromWin32(opensf::win32::ArithmeticOverflow));
            expect(flattened.GetRawPointer() == nullptr);

            Common::ComPointer<IFabricTransportMessage> wrapper;
            expect(ComFabricTransportMessage::Create(std::move(source), wrapper.InitializationAddress()) == S_OK) << fatal;
            Transport::MessageUPtr result;
            hr = ComFabricTransportMessage::ToNativeTransportMessage(wrapper.GetRawPointer(), {}, result);
            expect(hr == opensf::win32::FromWin32(opensf::win32::ArithmeticOverflow));
            expect(result == nullptr);
        };

        "MessageBuffers/RejectHeaderLongerThanBody"_test = []
        {
            std::byte data[]{std::byte{1}, std::byte{2}};
            auto source = MakeMessage({{data, sizeof(data)}});
            source->Headers.Add(FabricTransportMessageHeader{3});
            Common::ComPointer<IFabricTransportMessage> wrapper;
            expect(ComFabricTransportMessage::Create(std::move(source), wrapper.InitializationAddress()) == E_INVALIDARG);
            expect(wrapper.GetRawPointer() == nullptr);
        };
    };
}
