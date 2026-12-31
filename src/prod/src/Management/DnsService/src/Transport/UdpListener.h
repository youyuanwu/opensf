// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <cstdint>

import opensf.asio;

namespace DNS
{
    using ::_delete;

    class UdpListener :
        public KAsyncContextBase,
        public IUdpListener
    {
        K_FORCE_SHARED(UdpListener);
        K_SHARED_INTERFACE_IMP(IUdpListener);

    public:
        static void Create(
            /* [out] */ UdpListener::SPtr& spServer,
            /* [in] */ KAllocator& allocator,
            /* [in] */ const IDnsTracer::SPtr& spTracer,
            /* [in] */ const INetIoManager::SPtr& spManager,
            asio::io_context& context,
            /* [in] */ bool fEnableSocketAddressReuse
        );

    private:
        UdpListener(
            /* [in] */ const IDnsTracer::SPtr& spTracer,
            /* [in] */ const INetIoManager::SPtr& spManager,
            asio::io_context& context,
            /* [in] */ bool fEnableSocketAddressReuse
        );

    public:
        // IUdpListener Impl.
        virtual bool StartListener(
            /* [in][optional] */ KAsyncContextBase* const parent,
            /* [in][out] */ std::uint16_t& port,
            /* [in] */ UdpListenerCallback completionCallback
        ) override;

        virtual bool CloseAsync() override;

        virtual void ReadAsync(
            /* [out] */ KBuffer& buffer,
            /* [out] */ ISocketAddress& addressFrom,
            /* [in] */ UdpReadOpCompletedCallback readCallback,
            /* [in] */ std::uint32_t timeoutInMs
        ) override;

        virtual void WriteAsync(
            /* [in] */ KBuffer& buffer,
            /* [in] */ std::uint32_t numberOfBytesToWrite,
            /* [in] */ ISocketAddress& addressTo,
            /* [in] */ UdpWriteOpCompletedCallback writeCallback
        ) override;

    private:
        // KAsyncContextBase Impl.
        using KAsyncContextBase::Start;

        virtual void OnStart() override;
        virtual void OnCancel() override;
        virtual void OnCompleted() override;

    private:
        void Cleanup();

        IDnsTracer& Tracer() { return *_spTracer; }

    private:
        INetIoManager::SPtr _spManager;
        IDnsTracer::SPtr _spTracer;
        std::uint16_t _port;
        UdpListenerCallback _openCallback;
        UdpListenerCallback _closeCallback;
        asio::ip::udp::socket _socket;
#if !defined(PLATFORM_UNIX)
        PVOID _ioRegistrationContext = nullptr;
#endif
        bool _fEnableSocketAddressReuse;
    };
}
