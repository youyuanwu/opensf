// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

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
            UdpListener::SPtr& spServer,
            KAllocator& allocator,
            const IDnsTracer::SPtr& spTracer,
            const INetIoManager::SPtr& spManager,
            asio::io_context& context,
            bool fEnableSocketAddressReuse
        );

    private:
        UdpListener(
            const IDnsTracer::SPtr& spTracer,
            const INetIoManager::SPtr& spManager,
            asio::io_context& context,
            bool fEnableSocketAddressReuse
        );

    public:
        // IUdpListener Impl.
        virtual bool StartListener(
            KAsyncContextBase* const parent,
            USHORT& port,
            UdpListenerCallback completionCallback
        ) override;

        virtual bool CloseAsync() override;

        virtual void ReadAsync(
            KBuffer& buffer,
            ISocketAddress& addressFrom,
            UdpReadOpCompletedCallback readCallback,
            ULONG timeoutInMs
        ) override;

        virtual void WriteAsync(
            KBuffer& buffer,
            ULONG numberOfBytesToWrite,
            ISocketAddress& addressTo,
            UdpWriteOpCompletedCallback writeCallback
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
        USHORT _port;
        UdpListenerCallback _openCallback;
        UdpListenerCallback _closeCallback;
        asio::ip::udp::socket _socket;
#if !defined(PLATFORM_UNIX)
        PVOID _ioRegistrationContext = nullptr;
#endif
        bool _fEnableSocketAddressReuse;
    };
}
