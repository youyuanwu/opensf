#include <arpa/inet.h>
#include <ktl.h>
#include "INetIoManager.h"

import std;
import boost.ut;
import opensf.asio;

namespace
{
    using namespace DNS;
    using namespace boost::ut;
    using asio::ip::udp;

    struct Tracer final : KShared<Tracer>, IDnsTracer
    {
        K_SHARED_INTERFACE_IMP(IDnsTracer);
    public:
        void Trace(DnsTraceLevel, LPCSTR, KVariant, KVariant, KVariant, KVariant) override {}
        void TracesDnsServiceStartingOpen(std::uint32_t) override {}
        void TraceDnsExchangeOpRemoteResolve(std::uint32_t) override {}
        void TraceDnsExchangeOpReadQuestion(std::uint32_t) override {}
        void TraceDnsExchangeOpFabricResolve(std::uint32_t) override {}
    };

    void CheckListener(KAllocator& allocator)
    {
        IDnsTracer::SPtr tracer = _new(KTL_TAG_TEST, allocator) Tracer();
        INetIoManager::SPtr manager;
        CreateNetIoManager(manager, allocator, tracer, 4);
        manager->StartManager(nullptr);
        KFinally([&] { manager->CloseAsync(); });

        IUdpListener::SPtr listener;
        manager->CreateUdpListener(listener, false);
        KAutoResetEvent closed, read, written;
        UdpListenerCallback onClose([&](NTSTATUS) { closed.SetEvent(); });
        std::uint16_t port = 0;
        expect(listener->StartListener(nullptr, port, onClose) && port != 0) << fatal;

        asio::io_context context;
        auto loopback = asio::ip::address_v4::loopback();
        udp::socket peer(context, udp::endpoint(loopback, 0));
        ISocketAddress::SPtr destination, sender;
        CreateSocketAddress(destination, allocator, htonl(loopback.to_uint()), htons(peer.local_endpoint().port()));
        CreateSocketAddress(sender, allocator);
        KBuffer::SPtr buffer;
        expect(ktl::status::succeeded(KBuffer::Create(32, buffer, allocator))) << fatal;
        std::memcpy(buffer->GetBuffer(), "ping", 4);
        listener->WriteAsync(*buffer, 4, *destination, UdpWriteOpCompletedCallback(
            [&](NTSTATUS status, std::uint32_t size) {
                KInvariant(status == STATUS_SUCCESS && size == 4);
                written.SetEvent();
            }));
        expect(written.WaitUntilSet(5000)) << fatal;

        std::array<char, 4> packet{};
        udp::endpoint source;
        expect(peer.receive_from(asio::buffer(packet), source) == 4u) << fatal;
        expect(source.port() == port && std::memcmp(packet.data(), "ping", 4) == 0);
        peer.send_to(asio::buffer("pong", 4), source);
        listener->ReadAsync(*buffer, *sender, UdpReadOpCompletedCallback(
            [&](NTSTATUS status, KBuffer& received, std::uint32_t size) {
                KInvariant(status == STATUS_SUCCESS && size == 4);
                KInvariant(std::memcmp(received.GetBuffer(), "pong", 4) == 0);
                read.SetEvent();
            }), 5000);
        expect(read.WaitUntilSet(5000)) << fatal;
        expect(sender->Size() == destination->Size() &&
               std::memcmp(sender->Address(), destination->Address(), sender->Size()) == 0);

        listener->ReadAsync(*buffer, *sender, UdpReadOpCompletedCallback(
            [&](NTSTATUS status, KBuffer&, std::uint32_t size) {
                KInvariant(status == WSA_OPERATION_ABORTED && size == 0);
                read.SetEvent();
            }), 10);
        expect(read.WaitUntilSet(5000)) << fatal;
        udp::socket probe(context, udp::v4());
        std::error_code bindError;
        probe.bind(udp::endpoint(loopback, port), bindError);
        expect(bindError == std::errc::address_in_use) << fatal;
        expect(listener->CloseAsync() && closed.WaitUntilSet(5000)) << fatal;
        auto previous = port;
        expect(listener->StartListener(nullptr, port, onClose) && port == previous) << fatal;
        expect(listener->CloseAsync() && closed.WaitUntilSet(5000)) << fatal;
    }
}

int main()
{
    if (!ktl::status::succeeded(KtlSystem::Initialize())) { return 1; }
    KFinally([] { KtlSystem::Shutdown(); });
    "DnsUdp/LoopbackTimeoutAndRebind"_test = [] { CheckListener(KtlSystem::GlobalNonPagedAllocator()); };
}
