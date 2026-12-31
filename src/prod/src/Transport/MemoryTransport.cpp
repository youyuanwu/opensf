// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include "Common/ThreadRandom.h"
#include "Transport/ComponentImports.h"
#include "Transport/DatagramDeclarations.h"
#include "Transport/TransportSecurity.h"
#include "Transport/Constants.h"
#include "Transport/Message.h"

module opensf.transport.memory;

import std;
import opensf.common.strings;
import opensf.common.tracing;

namespace Transport
{
    class MemoryTransport : public IDatagramTransport, public std::enable_shared_from_this<MemoryTransport>, public Common::TextTraceComponent<Common::TraceTaskCodes::Transport>
    {
        DENY_COPY(MemoryTransport);

    public:
        static std::size_t TransportCount();

        MemoryTransport(std::wstring const & name, std::wstring const & id);
        ~MemoryTransport() override;

        std::wstring const & get_IdString() const override;

        Common::ErrorCode Start(bool completeStart = true) override;
        Common::ErrorCode CompleteStart() override;
        void Stop(Common::TimeSpan timeout = Common::TimeSpan::Zero) override;

        std::wstring const & TraceId() const override;

        void SetInstance(std::uint64_t instance) override;

        TransportSecuritySPtr Security() const override;
        Common::ErrorCode SetSecurity(SecuritySettings const & securitySettings) override;

        void SetFrameHeaderErrorChecking(bool) override {}
        void SetMessageErrorChecking(bool) override {}

        void SetMessageHandler(MessageHandler const & handler) override;

        std::size_t SendTargetCount() const override;

        Common::ErrorCode SendOneWay(
            ISendTarget::SPtr const & target,
            MessageUPtr && message,
            Common::TimeSpan expiration = Common::TimeSpan::MaxValue,
            TransportPriority::Enum = TransportPriority::Normal) override;

        void SetConnectionAcceptedHandler(ConnectionAcceptedHandler const &) override;
        void RemoveConnectionAcceptedHandler() override;

        DisconnectHHandler RegisterDisconnectEvent(DisconnectEventHandler eventHandler) override;
        bool UnregisterDisconnectEvent(DisconnectHHandler hHandler) override;

        void SetConnectionFaultHandler(ConnectionFaultHandler const & handler) override;
        void RemoveConnectionFaultHandler() override;

        Common::ErrorCode SetPerTargetSendQueueLimit(std::uint32_t limitInBytes) override;
        Common::ErrorCode SetOutgoingMessageExpiration(Common::TimeSpan expiration) override;

        std::wstring const & ListenAddress() const override;

        void DisableSecureSessionExpiration() override;

        void DisableThrottle() override;
        void AllowThrottleReplyMessage() override;

        void DisableListenInstanceMessage() override {}

        void SetClaimsRetrievalMetadata(ClaimsRetrievalMetadata &&) override { };
        void SetClaimsRetrievalHandler(ClaimsRetrievalHandler const &) override { };
        void RemoveClaimsRetrievalHandler() override { }

        void SetClaimsHandler(ClaimsHandler const & handler) override;
        void RemoveClaimsHandler() override;

        void SetMaxIncomingFrameSize(std::uint32_t) override {}
        void SetMaxOutgoingFrameSize(std::uint32_t) override {}

        Common::TimeSpan ConnectionOpenTimeout() const override;
        void SetConnectionOpenTimeout(Common::TimeSpan timeout) override;

        Common::TimeSpan ConnectionIdleTimeout() const override;
        void SetConnectionIdleTimeout(Common::TimeSpan idleTimeout) override;

        Common::TimeSpan KeepAliveTimeout() const override;
        void SetKeepAliveTimeout(Common::TimeSpan timeout) override;

        void EnableInboundActivityTracing() override;

        void SetBufferFactory(std::unique_ptr<IBufferFactory> && bufferFactory) override;

        void DisableAllPerMessageTraces() override;

#ifdef PLATFORM_UNIX
        Common::EventLoopPool* EventLoops() const override;
        void SetEventLoopPool(Common::EventLoopPool* pool) override;
        void SetEventLoopReadDispatch(bool) override {}
        void SetEventLoopWriteDispatch(bool) override {}
#endif

    private:
        // Returns an empty pointer if the remote address does not already exists
        ISendTarget::SPtr Resolve(
            std::wstring const & address,
            std::wstring const & targetId,
            std::wstring const & sspiTarget,
            std::uint64_t instance) override;

        void HandleMessage(MessageUPtr && message, ISendTarget::SPtr const & sender);

        void EnqueueMessage(std::shared_ptr<MemoryTransport> & transport, MessageUPtr && message, ISendTarget::SPtr const & sender);

        void PumpIncomingMessages();

        std::wstring const traceId_;
        bool started_;
        bool stopped_;
        std::wstring name_;
        MessageHandler messageHandler_;
        ConnectionFaultHandler faultHandler_;
        DisconnectEvent disconnectEvent_;
        ISendTarget::SPtr myTarget_;

        Common::ExclusiveLock messageTableLock_;
        std::queue<std::pair<MessageUPtr, ISendTarget::SPtr >> incomingMessages_;

        TransportSecuritySPtr security_;

        struct MemorySendTarget : public ISendTarget
        {
            DENY_COPY(MemorySendTarget);

            std::wstring name_;
            std::wstring const id_;
            std::wstring const traceId_;
            std::weak_ptr<MemoryTransport> target_;

            MemorySendTarget(std::wstring const & name, std::wstring const & id)
                : name_(name)
                , id_(id)
                , traceId_(id.empty()? Common::wformatString("{0}", TextTraceThis) : Common::wformatString("{0}-{1}", TextTraceThis, id))
            {
            }

            std::wstring const & Address() const override { return name_; }

            std::wstring const & LocalAddress() const override { Common::Assert::CodingError("Unsupported API"); }//jc

            std::wstring const & Id() const override { return id_; }
            std::wstring const & TraceId() const override { return traceId_; }

            bool IsAnonymous() const override { return name_.empty(); }

            std::size_t ConnectionCount() const override { return 1; }
        };
    };
}

Transport::IDatagramTransportSPtr Transport::CreateMemoryTransport(
    std::wstring const & address, std::wstring const & id)
{
    return std::make_shared<MemoryTransport>(address, id);
}

using namespace Transport;
using namespace Common;

static Global<ExclusiveLock> transportTableLock = make_global<ExclusiveLock>();
static Global<TransportTable> transportTable = make_global<TransportTable>();

// static
std::size_t MemoryTransport::TransportCount()
{
    return transportTable->Count();
}

MemoryTransport::MemoryTransport(std::wstring const & name, std::wstring const & id)
    : started_(false)
    , stopped_(false)
    , traceId_(id.empty()? wformatString("{0}", TraceTransport) : wformatString("{0}-{1}", TraceTransport, id))
    , name_(name)
    , messageHandler_()
    , myTarget_(std::make_shared<MemorySendTarget>(name, id))
    , messageTableLock_()
    , incomingMessages_()
    , security_(std::make_shared<TransportSecurity>())
{
    Sockets::Startup();
}

MemoryTransport::~MemoryTransport()
{
    if (!stopped_)
    {
        Stop();
    }

    WriteInfo(Constants::MemoryTrace, "Released: {0} {1}", this->name_, this->get_IdString());
}

ErrorCode MemoryTransport::Start(bool)
{
    // lock the check/add
    AcquireExclusiveLock lock(*transportTableLock);

    // create empty pointer
    std::shared_ptr<MemoryTransport> transport;
    if (StringUtility::EndsWith<std::wstring>(this->name_, L":0"))
    {
        this->name_ = this->name_.substr(0, this->name_.size() - 2);
        std::wstring name;
        do
        {
            int port = ThreadRandom::Next(25536) + 40000;
            name = wformatString("{0}:{1}", this->name_, port);
        } while (transportTable->Contains(name));
        this->name_ = name;
    }
    else if (transportTable->Contains(this->name_))
    {
        WriteWarning(Constants::MemoryTrace, "address already exists: {0}", this->name_);

        return Common::ErrorCode(Common::ErrorCodeValue::AddressAlreadyInUse);
    }

    // set the weak pointer in the send target
    std::shared_ptr<MemorySendTarget> memorySendTarget = std::dynamic_pointer_cast<MemorySendTarget>(this->myTarget_);

    auto thisSPtr = this->shared_from_this();

    memorySendTarget->target_ = std::weak_ptr<MemoryTransport>(thisSPtr);
    memorySendTarget->name_ = this->name_;

    if (this->name_.size() > 0)
    {
        transportTable->Add(this->name_, std::weak_ptr<MemoryTransport>(thisSPtr));
    }

    WriteInfo(Constants::MemoryTrace, "Started {0} {1}", name_, get_IdString());

    this->started_ = true;

    return ErrorCode::Success();
}

ErrorCode MemoryTransport::CompleteStart()
{
    return ErrorCodeValue::Success;
}

void MemoryTransport::SetMessageHandler(MessageHandler const & handler)
{
    AcquireExclusiveLock lock(*transportTableLock);
    if (!this->stopped_)
    {
        this->messageHandler_ = handler;
        WriteInfo(Constants::MemoryTrace, "Set msg handler {0} {1}", name_, get_IdString());
    }
}

ISendTarget::SPtr MemoryTransport::Resolve(
    std::wstring const & address, std::wstring const & targetId, std::wstring const & sspiTarget, std::uint64_t instance)
{
    instance;
    sspiTarget;

    ASSERT_IFNOT(this->started_, "Transport has not been started");

    WriteNoise(Constants::MemoryTrace, "Resolving: {0}", address);
    std::wstring effectiveAddress = TargetAddressToTransportAddress(address);

    AcquireExclusiveLock lock(*transportTableLock);

    std::weak_ptr<IDatagramTransport> item;
    if (transportTable->TryGet(effectiveAddress, item))
    {
        // if we found the transport, return its target
        std::shared_ptr<IDatagramTransport> transport = item.lock();
        if (transport)
        {
            std::shared_ptr<MemoryTransport> memoryTarget = std::dynamic_pointer_cast<MemoryTransport>(transport);
            return memoryTarget->myTarget_;
        }
    }

    auto memoryTarget =  std::make_shared<MemorySendTarget>(targetId, targetId);
    memoryTarget->name_ = effectiveAddress;
    return memoryTarget;
}

Common::ErrorCode MemoryTransport::SendOneWay(
    ISendTarget::SPtr const & target, 
    MessageUPtr && message, 
    TimeSpan,
    TransportPriority::Enum)
{
    ASSERT_IFNOT(this->started_, "Transport has not been started");

    std::shared_ptr<MemorySendTarget> memorySendTarget = std::dynamic_pointer_cast<MemorySendTarget>(target);
    std::shared_ptr<MemoryTransport> lockedTarget = memorySendTarget->target_.lock();
    ConnectionFaultHandler faultHandler = nullptr;

    if(!lockedTarget || lockedTarget->stopped_)
    {
        AcquireExclusiveLock lock(*transportTableLock);

        std::weak_ptr<IDatagramTransport> item;
        bool foundTransport = false;
        if (transportTable->TryGet(memorySendTarget->name_, item))
        {
            std::shared_ptr<IDatagramTransport> transport = item.lock();
            if (transport)
            {
                // Update the weak_ptr to the valid one
                memorySendTarget->target_ = std::weak_ptr<MemoryTransport>(std::dynamic_pointer_cast<MemoryTransport>(transport));

                lockedTarget = memorySendTarget->target_.lock();
                foundTransport = true;
            }
        }

        if(!foundTransport)
        {
            lockedTarget = nullptr;
            WriteWarning(Constants::MemoryTrace, "target {0} does not exist, dropping message {1}, Actor = {2}, Action = '{3}'", 
                memorySendTarget->name_, message->TraceId(), message->Actor, message->Action);
            faultHandler = faultHandler_;
        }
    }

    if (!lockedTarget)
    {
        if (faultHandler)
        {
            faultHandler(*memorySendTarget, ErrorCodeValue::OperationFailed);
        }
        disconnectEvent_.Fire(DisconnectEventArgs(memorySendTarget.get(), ErrorCodeValue::OperationFailed));
        return ErrorCodeValue::OperationFailed;
    }

    // the target of the message will add the message into it's queue for processing and start a thread if needed.  Pass myTarget_ so the receiver knows who sent it
    ASSERT_IFNOT(this->myTarget_, "Send target is not set");
    lockedTarget->EnqueueMessage(lockedTarget, std::make_unique<Message>(*message), this->myTarget_);

    message = nullptr;

    return ErrorCodeValue::Success;
}

void MemoryTransport::HandleMessage(MessageUPtr && message, ISendTarget::SPtr const & sender)
{
    ASSERT_IFNOT(this->started_, "Transport has not been started");

    // incoming message, handle it with default handler
    MessageHandler tempHandler;
    {
        AcquireReadLock grab(*transportTableLock);
        tempHandler = messageHandler_;
    }

    if (tempHandler)
    {
        tempHandler(message, sender);
    }
    else
    {
        // TODO: handle message dropping
        WriteWarning(Constants::MemoryTrace, "null handler, dropping message {0}, Actor = {1}, Action = '{2}' stopped={3}", message->TraceId(), message->Actor, message->Action, this->stopped_);
    }
}

// place message in target transport's queue and invoke a thread to drain it
void MemoryTransport::EnqueueMessage(std::shared_ptr<MemoryTransport> & transport, MessageUPtr && message, ISendTarget::SPtr const & sender)
{
    ASSERT_IFNOT(this->started_, "Transport has not been started");

    WriteNoise(Constants::MemoryTrace, traceId_, "enqueue message {0}", message->TraceId());

    AcquireExclusiveLock lock(this->messageTableLock_);

    this->incomingMessages_.push(std::make_pair(std::move(message), sender));

    if (this->incomingMessages_.size() == 1)
    {
        // = will copy the shared ptr by ref to keep it alive
        Common::Threadpool::Post([=]() { transport->PumpIncomingMessages();});
    }
    else
    {
        WriteNoise(Constants::MemoryTrace, traceId_, "message pump already running");
    }
}

// while the queue has messages, dispatch them 1 at a time and exit when it is empty
void MemoryTransport::PumpIncomingMessages()
{
    ASSERT_IFNOT(this->started_, "Transport has not been started");

    WriteNoise(Constants::MemoryTrace, traceId_, "starting message pump");

    for( ;; )
    {
        MessageUPtr message;
        ISendTarget::SPtr target;

        {   // scope the lock
            AcquireExclusiveLock lock(this->messageTableLock_);

            if (this->incomingMessages_.empty())
            {
                WriteNoise(Constants::MemoryTrace, traceId_, "leaving message pump");
                break;
            }

            message = std::move(this->incomingMessages_.front().first);
            target = std::move(this->incomingMessages_.front().second);

            this->incomingMessages_.pop();
        }

        // dispatch outside lock
        this->HandleMessage(std::move(message), target);
    }
}

void MemoryTransport::SetConnectionAcceptedHandler(ConnectionAcceptedHandler const & handler)
{
    (void)handler;
}

void MemoryTransport::RemoveConnectionAcceptedHandler()
{
}

IDatagramTransport::DisconnectHHandler MemoryTransport::RegisterDisconnectEvent(DisconnectEventHandler eventHandler)
{
    AcquireExclusiveLock lock(*transportTableLock);

    if (stopped_) return DisconnectEvent::InvalidHHandler;

    return disconnectEvent_.Add(eventHandler);
}

bool MemoryTransport::UnregisterDisconnectEvent(DisconnectHHandler hHandler)
{
    AcquireExclusiveLock lock(*transportTableLock);
    return disconnectEvent_.Remove(hHandler);
}

void MemoryTransport::SetConnectionFaultHandler(ConnectionFaultHandler const & handler)
{
    AcquireExclusiveLock lock(*transportTableLock);
    if (!this->stopped_)
    {
        faultHandler_ = handler;
        WriteInfo(Constants::MemoryTrace, "Set fault handler {0} {1}", name_, get_IdString());
    }
}

void MemoryTransport::RemoveConnectionFaultHandler()
{
    AcquireExclusiveLock lock(*transportTableLock);
    faultHandler_ = nullptr;
}

ErrorCode MemoryTransport::SetPerTargetSendQueueLimit(std::uint32_t limitInBytes)
{
    limitInBytes;
    return ErrorCode();
}

ErrorCode MemoryTransport::SetOutgoingMessageExpiration(Common::TimeSpan expiration)
{
    expiration;
    return ErrorCode();
}

std::wstring const & MemoryTransport::ListenAddress() const
{
    return name_;
}

std::wstring const & MemoryTransport::get_IdString() const
{
    return myTarget_->Id();
}

void MemoryTransport::Stop(TimeSpan)
{
    AcquireExclusiveLock lock(*transportTableLock);

    messageHandler_ = nullptr;
    disconnectEvent_.Close();
    faultHandler_ = nullptr;

    if (this->started_ && !this->stopped_ && name_.size() > 0)
    {
        transportTable->Remove(this->name_);
    }

    this->stopped_ = true;
    WriteInfo(Constants::MemoryTrace, "Stop {0} {1}", this->name_, get_IdString());
}

TransportSecuritySPtr MemoryTransport::Security() const
{
    return security_;
}

ErrorCode MemoryTransport::SetSecurity(SecuritySettings const &)
{
    return ErrorCode::Success();
}

void MemoryTransport::SetInstance(std::uint64_t)
{
}

TimeSpan MemoryTransport::ConnectionIdleTimeout() const
{
    return TimeSpan::MaxValue;
}

void MemoryTransport::SetConnectionIdleTimeout(Common::TimeSpan)
{
}

void MemoryTransport::DisableSecureSessionExpiration() 
{
}

void MemoryTransport::DisableThrottle() 
{
}

void MemoryTransport::AllowThrottleReplyMessage() 
{
}

void MemoryTransport::SetClaimsHandler(ClaimsHandler const &)
{
}

void MemoryTransport::RemoveClaimsHandler()
{
}

TimeSpan MemoryTransport::KeepAliveTimeout() const
{
    return TimeSpan::Zero;
}

void MemoryTransport::SetKeepAliveTimeout(Common::TimeSpan)
{
}

std::size_t MemoryTransport::SendTargetCount() const
{
    return 0;
}

void MemoryTransport::EnableInboundActivityTracing()
{
}

TimeSpan MemoryTransport::ConnectionOpenTimeout() const
{
    return TimeSpan::Zero;
}

void MemoryTransport::SetConnectionOpenTimeout(Common::TimeSpan)
{
}

std::wstring const & MemoryTransport::TraceId() const
{
    return traceId_;
}

void MemoryTransport::SetBufferFactory(std::unique_ptr<IBufferFactory> &&)
{
}

void MemoryTransport::DisableAllPerMessageTraces()
{
}

#ifdef PLATFORM_UNIX

EventLoopPool* MemoryTransport::EventLoops() const
{
    return nullptr;
}

void MemoryTransport::SetEventLoopPool(EventLoopPool*)
{
}

#endif
