// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "TransportTypes.h"
#include "Common/Endpoint.h"
#include "Transport/ActionHeader.h"
#include "Transport/MessageHeaderTraceTypes.h"
#include "Transport/TcpTransportUtility.h"
#include "Transport/TransportSecurityTypes.h"
#include "Transport/UnreliableTransport.h"
#include "ReplicationFromHeader.h"
#include "ReplicationAckMessageBody.h"
#include "StartCopyMessageBody.h"
#include "InduceFaultMessageBody.h"
#include "ReplicationOperationHeader.h"
#include "ReplicationOperationBodyHeader.h"
#include "CopyOperationHeader.h"
#include "CopyContextOperationHeader.h"
#include "OperationAckHeader.h"
#include "AckMessageBody.h"
#include "OperationErrorHeader.h"

import std;
import opensf.common.tracing;
import opensf.replication.operations;

using namespace Reliability::ReplicationComponent;
using namespace Transport;
using namespace Common;

namespace TransportTraceTagPrefix
{
    static Common::GlobalWString ReplicationAck = Common::make_global<std::wstring>(L"Ack");
    static Common::GlobalWString ReplicationOperation = Common::make_global<std::wstring>(L"R");
    static Common::GlobalWString CopyOperation = Common::make_global<std::wstring>(L"C");
    static Common::GlobalWString CopyContextOperation = Common::make_global<std::wstring>(L"CC");
    static Common::GlobalWString StartCopy = Common::make_global<std::wstring>(L"SC");
    static Common::GlobalWString CopyContextAck = Common::make_global<std::wstring>(L"CCAck");
    static Common::GlobalWString RequestAck = Common::make_global<std::wstring>(L"RAck");
    static Common::GlobalWString InduceFault = Common::make_global<std::wstring>(L"InduceFault");
}

GlobalWString ReplicationTransport::ReplicationAckAction = make_global<std::wstring>(L"ReplicationAck");
GlobalWString ReplicationTransport::ReplicationOperationAction = make_global<std::wstring>(L"ReplicationOperation");
GlobalWString ReplicationTransport::ReplicationOperationBodyAction = make_global<std::wstring>(L"ReplicationOperationBody");
GlobalWString ReplicationTransport::CopyOperationAction = make_global<std::wstring>(L"CopyOperation");
GlobalWString ReplicationTransport::CopyContextOperationAction = make_global<std::wstring>(L"CopyContextOperation");
GlobalWString ReplicationTransport::CopyContextAckAction = make_global<std::wstring>(L"CopyContextAckAction");
GlobalWString ReplicationTransport::StartCopyAction = make_global<std::wstring>(L"StartCopy");
GlobalWString ReplicationTransport::RequestAckAction = make_global<std::wstring>(L"RequestAck");
GlobalWString ReplicationTransport::InduceFaultAction = make_global<std::wstring>(L"InduceFault");

ReplicationTransport::ReplicationTransport(
    std::wstring const & endpoint,
    std::wstring const & id) :
    unicastTransport_(DatagramTransportFactory::CreateTcp(endpoint, id, L"Replication")),
    endpoint_(),
    publishEndpoint_(),
    demuxer_(),
    securitySettings_(),
    securitySettingsLock_(),
    maxMessageSize_(0),
    maxPendingUnsentBytes_(-1)
{
    REGISTER_MESSAGE_HEADER(ReplicationActorHeader);
    REGISTER_MESSAGE_HEADER(ReplicationOperationHeader);
    REGISTER_MESSAGE_HEADER(ReplicationOperationBodyHeader)
    REGISTER_MESSAGE_HEADER(CopyOperationHeader);
    REGISTER_MESSAGE_HEADER(ReplicationFromHeader);
    REGISTER_MESSAGE_HEADER(CopyContextOperationHeader);
    REGISTER_MESSAGE_HEADER(OperationAckHeader);
    REGISTER_MESSAGE_HEADER(OperationErrorHeader);

#ifdef PLATFORM_UNIX
    unicastTransport_->SetEventLoopReadDispatch(false);
    unicastTransport_->SetEventLoopWriteDispatch(false);
#endif
    unicastTransport_->DisableThrottle();
    unicastTransport_->DisableAllPerMessageTraces();

    // ReplicationTransport's root isn't a good root for the demuxer since the lifetime's don't match up
    this->demuxer_ = std::make_unique<ReplicationDemuxer>(*this, unicastTransport_);
}

ReplicationTransport::~ReplicationTransport()
{
    Stop();
}

std::shared_ptr<ReplicationTransport> ReplicationTransport::Create(std::wstring const & address, std::wstring const& id)
{
    auto transportSPtr = std::shared_ptr<ReplicationTransport>(
        new ReplicationTransport(address, id));

    // all messages now pass through unreliable transport.
    // Which will be bypassed in case there is no unreliable transport behavior specified.    
    transportSPtr->unicastTransport_ = DatagramTransportFactory::CreateUnreliable(*transportSPtr, transportSPtr->unicastTransport_);   

    return transportSPtr;
}

ErrorCode ReplicationTransport::SetSecurity(SecuritySettings const& securitySettings)
{
    SecuritySettings securitySettingsCopy(securitySettings);
    securitySettingsCopy.EnablePeerToPeerMode();

    if (SecurityProvider::IsWindowsProvider(securitySettingsCopy.SecurityProvider())
        && securitySettingsCopy.RemoteSpn().empty())
    {
        TransportSecurity transportSecurity;
        if (!transportSecurity.RunningAsMachineAccount())
        {
            // Not running as machine account, thus all replicas must be running as the same account.
            // So, when RemoteSpn is not set, we can fall back on downlevel logon name of this process.
            securitySettingsCopy.SetRemoteSpn(transportSecurity.LocalWindowsIdentity());
        }
    }

    auto error = this->unicastTransport_->SetSecurity(securitySettingsCopy);
    if (error.IsSuccess())
    {
        // Remember the security settings 
        AcquireWriteLock grab(securitySettingsLock_);
        this->securitySettings_ = securitySettingsCopy;
    }

    return error;
}

bool ReplicationTransport::SecuritySettingsMatch(SecuritySettings const & securitySettings) const
{
    AcquireReadLock grab(securitySettingsLock_);
    return this->securitySettings_ == securitySettings;
}

ErrorCode ReplicationTransport::Start(
    /* [in] */ std::wstring const & publishAddress,
    /* [in][optional] */ SecuritySettings const & securitySettings)
{
    auto errorCode = this->SetSecurity(securitySettings);
    if (!errorCode.IsSuccess())
    {
        return errorCode;
    }

    errorCode = this->demuxer_->Open();
    if (!errorCode.IsSuccess())
    {
        return errorCode;
    }

    errorCode = this->unicastTransport_->Start();
    if (errorCode.IsSuccess())
    {
        this->endpoint_ = unicastTransport_->ListenAddress();

        publishEndpoint_ = L""; // In case Start is called multiple times on the same object
        Common::StringWriter writer(publishEndpoint_);
        std::uint16_t port = TcpTransportUtility::ParsePortString(endpoint_);
        std::wstring host = TcpTransportUtility::ParseHostString(publishAddress);
        auto endpoint = TcpTransportUtility::ConstructAddressString(host, port);

        writer << endpoint;

        ReplicatorEventSource::Events->TransportStart(
            endpoint_,
            publishEndpoint_);
    }

    return errorCode;
}

void ReplicationTransport::Stop()
{
    ReplicatorEventSource::Events->TransportStop(endpoint_);
    
    this->demuxer_->Abort();
    this->unicastTransport_->Stop();
}

ISendTarget::SPtr ReplicationTransport::ResolveTarget(std::wstring const & endpoint, std::wstring const& id)
{
    return unicastTransport_->ResolveTarget(endpoint, id);
}

MessageUPtr ReplicationTransport::CreateAckMessage(
    FABRIC_SEQUENCE_NUMBER replicationReceivedLSN, 
    FABRIC_SEQUENCE_NUMBER replicationQuorumLSN,
    FABRIC_SEQUENCE_NUMBER copyReceivedLSN,
    FABRIC_SEQUENCE_NUMBER copyQuorumLSN,
    int errorCodeValue)
{
    MessageUPtr message = std::make_unique<Transport::Message>(ReplicationAckMessageBody(
        replicationReceivedLSN, 
        replicationQuorumLSN, 
        copyReceivedLSN, 
        copyQuorumLSN));

    message->Headers.Add(MessageIdHeader());

    if (errorCodeValue != 0)
    {
        message->Headers.Add(OperationErrorHeader(errorCodeValue));
    }

    if (Constants::NonInitializedLSN == copyReceivedLSN &&
        Constants::NonInitializedLSN == copyQuorumLSN)
    {
        // If copy is done, use only replication LSN's in trace
        message->SetLocalTraceContext(std::move(wformatString("{0}:{1},{2}", TransportTraceTagPrefix::ReplicationAck, replicationReceivedLSN, replicationQuorumLSN)));
    }
    else
    {
        message->SetLocalTraceContext(std::move(wformatString("{0}:{1},{2}:{3},{4}", TransportTraceTagPrefix::ReplicationAck, replicationReceivedLSN, replicationQuorumLSN, copyReceivedLSN, copyQuorumLSN)));
    }

    return std::move(message);
}

void ReplicationTransport::GetAckFromMessage(
    /* [in] */ Message & message,
    /* [out] */ FABRIC_SEQUENCE_NUMBER & replicationReceivedLSN,
    /* [out] */ FABRIC_SEQUENCE_NUMBER & replicationQuorumLSN,
    /* [out] */ FABRIC_SEQUENCE_NUMBER & copyReceivedLSN,
    /* [out] */ FABRIC_SEQUENCE_NUMBER & copyQuorumLSN,
    /* [out] */ int & errorCodeValue)
{
    OperationErrorHeader header;
    if (message.Headers.TryReadFirst(header))
    {
        errorCodeValue = header.ErrorCodeValue;
    }
    else
    {
        errorCodeValue = 0;
    }
    
    ReplicationAckMessageBody body;
    bool isBodyValid = message.GetBody<ReplicationAckMessageBody>(body);
    ASSERT_IF(!isBodyValid, "GetBody() in GetAckFromMessage failed with message status {0}", message.Status);
    replicationReceivedLSN = body.ReplicationReceivedLSN;
    replicationQuorumLSN = body.ReplicationQuorumLSN;
    copyReceivedLSN = body.CopyReceivedLSN;
    copyQuorumLSN = body.CopyQuorumLSN;
}

Transport::MessageUPtr ReplicationTransport::CreateCopyContextAckMessage(
    FABRIC_SEQUENCE_NUMBER sequenceNumber,
    int errorCodeValue)
{
    MessageUPtr message = std::make_unique<Transport::Message>(AckMessageBody(sequenceNumber));

    message->Headers.Add(MessageIdHeader());

    if (errorCodeValue != 0)
    {
        message->Headers.Add(OperationErrorHeader(errorCodeValue));
    }

    message->SetLocalTraceContext(std::move(wformatString("{0}:{1}", TransportTraceTagPrefix::CopyContextAck, sequenceNumber)));

    return std::move(message);
}

void ReplicationTransport::GetCopyContextAckFromMessage(
    /* [in] */ Transport::Message & message,
    /* [out] */ FABRIC_SEQUENCE_NUMBER & sequenceNumber,
    /* [out] */ int & errorCodeValue)
{
    OperationErrorHeader header;
    if (message.Headers.TryReadFirst(header))
    {
        errorCodeValue = header.ErrorCodeValue;
    }
    else
    {
        errorCodeValue = 0;
    }
    
    AckMessageBody ackBody;
    bool isBodyValid = message.GetBody(ackBody);
    ASSERT_IF(!isBodyValid, "GetBody() in GetCopyContextAckFromMessage failed with message status {0}", message.Status);
    sequenceNumber = ackBody.SequenceNumber;
}

MessageUPtr ReplicationTransport::CreateReplicationOperationMessage(
    ComOperationCPtr const & operation, 
    FABRIC_SEQUENCE_NUMBER lastSequenceNumberInBatch,
    FABRIC_EPOCH const & epoch,
    bool enableReplicationOperationHeaderInBody,
    FABRIC_SEQUENCE_NUMBER completedSequenceNumber)
{
    ASSERT_IFNOT(operation, "CreateReplicationOperationMessage: Null replication operation not allowed");

    Common::Win32ULong bufferCount;
    FABRIC_OPERATION_DATA_BUFFER const * replicaBuffers = nullptr;
    operation->GetData(&bufferCount, &replicaBuffers);

    FABRIC_SEQUENCE_NUMBER sequenceNumber = operation->SequenceNumber;
    std::vector<Common::const_buffer> buffers;
    std::vector<std::uint32_t> segmentSizes;
    std::vector<std::uint32_t> bufferCounts(1, bufferCount);

    for (std::uint32_t i = 0; i < bufferCount; ++i)
    {
        buffers.push_back(Common::const_buffer(replicaBuffers[i].Buffer, replicaBuffers[i].BufferSize));
        segmentSizes.push_back(replicaBuffers[i].BufferSize);
    }

    ReplicationOperationHeader opHeader(
        operation->Metadata,
        epoch,
        operation->Epoch,
        std::move(segmentSizes),
        sequenceNumber,
        sequenceNumber,
        lastSequenceNumberInBatch,
        std::move(bufferCounts),
        completedSequenceNumber);
    
    //serializing the replication operation header to bytes
    ByteBufferSPtr replicationOperationBodyHeaderBuffer;
    if (enableReplicationOperationHeaderInBody)
    {
        replicationOperationBodyHeaderBuffer = std::make_shared<ByteBuffer>();
        FabricSerializer::Serialize(&opHeader, *replicationOperationBodyHeaderBuffer);
    
        //adding the replicationOperationHeader as the first buffer.
        buffers.insert(buffers.begin(), Common::const_buffer(&(*replicationOperationBodyHeaderBuffer)[0], replicationOperationBodyHeaderBuffer->size()));
    }

    void * state = nullptr;

    ComOperationCPtr copy(operation);
    MoveCPtr<ComOperation> mover(std::move(copy));
    MessageUPtr message = std::make_unique<Message>(
        buffers,
        [mover, sequenceNumber, lastSequenceNumberInBatch, replicationOperationBodyHeaderBuffer] (std::vector<Common::const_buffer> const & buffers, void *)
        {
            //replicationOperationBodyHeaderBuffer is captured as its value is placed in the buffers that are sent out with the message
            //if not captures, it could be garbage collected and no correct message buffer will be sent.
            std::size_t size = 0;
            for (auto const & buffer : buffers)
            {
                size += buffer.size();
            }

            ReplicatorEventSource::Events->TransportMsgBatchCallback(
                Constants::ReplOperationTrace,
                sequenceNumber, 
                sequenceNumber, 
                lastSequenceNumberInBatch, 
                static_cast<std::uint64_t>(size));
        },
        state);

    //if allowed to add replication operation header in the body, then add the bodyHeader with the header size that is put in the body buffer
    //if not, add the operation header completely in the header
    if (enableReplicationOperationHeaderInBody)
    {
        ASSERT_IF(replicationOperationBodyHeaderBuffer == nullptr, "replication operation header buffer cannot be null");
        message->Headers.Add(ReplicationOperationBodyHeader(static_cast<std::uint32_t>(replicationOperationBodyHeaderBuffer->size())));
    }
    else
    {
        message->Headers.Add(opHeader);
    }
    
    message->Headers.Add(MessageIdHeader());

    message->SetLocalTraceContext(std::move(wformatString("{0}:{1}", TransportTraceTagPrefix::ReplicationOperation, sequenceNumber)));

    return std::move(message);
}

bool ReplicationTransport::ReadOperationHeaderInBodyBytes(
    /* [in] */ Transport::Message & message,
    /* [in][out] */ std::vector<Common::const_buffer> & msgBuffers,
    /* [out] */ ByteBuffer & bodyHeaderBytes)
{
    bool bodyHeaderDetected = false;
    ReplicationOperationBodyHeader bodyHeader;

    if (message.Headers.TryReadFirst(bodyHeader))
    {
        if (bodyHeader.ReplicationOperationBodyHeaderSize == 0)
        {
            Common::Assert::TestAssert("in-body operation header size cannot be 0");
            return false;
        }
        if (msgBuffers.size() > 0)
        {
            std::uint32_t remainingBytes = bodyHeader.ReplicationOperationBodyHeaderSize;
            while (remainingBytes > 0 && msgBuffers.size() > 0)
            {
                auto const bufferSize = msgBuffers[0].size();

                if (remainingBytes >= bufferSize)
                {
                    bodyHeaderBytes.insert(bodyHeaderBytes.end(), msgBuffers[0].cbegin(), msgBuffers[0].cend());
                    msgBuffers.erase(msgBuffers.begin());
                    remainingBytes -= static_cast<std::uint32_t>(bufferSize);
                }
                else
                {
                    bodyHeaderBytes.insert(bodyHeaderBytes.end(), msgBuffers[0].cbegin(), msgBuffers[0].cbegin() + remainingBytes);
                    msgBuffers[0] += remainingBytes;
                    remainingBytes = 0;
                }
            }

            //if there are still remaining bytes for the header to read but no more buffers are available, return false
            if (remainingBytes > 0)
            {
                ReplicatorEventSource::Events->ReplicationHeaderMissing(L"in-body operation header bytes are not received completely.");
                Common::Assert::TestAssert("in-body operation header bytes are not received completely.");
                return false;
            }

            bodyHeaderDetected = true;
        }
    }

    return bodyHeaderDetected;
}

bool ReplicationTransport::GetReplicationBatchOperationFromMessage(
    /* [in] */ Message & message,
    OperationAckCallback const & ackCallback,
    /* [out] */ std::vector<ComOperationCPtr> & batchOperation,
    /* [out] */ FABRIC_EPOCH & epoch,
    /* [out] */ FABRIC_SEQUENCE_NUMBER & completedSequenceNumber)
{
    //
    // Process ReplicationOperationHeader
    //
    std::vector<const_buffer> msgBuffers;
    bool isBodyValid = message.GetBody(msgBuffers);
    ASSERT_IF(!isBodyValid, "GetBody() in GetReplicationOperationFromMessage failed with message status {0}", message.Status);
    
    ReplicationOperationHeader header;
    bool bodyHeaderDetected = ReadInBodyOperationHeader(message, msgBuffers, header);

    if (bodyHeaderDetected || message.Headers.TryReadFirst(header))
    {
        std::vector<std::uint32_t> segmentSizes = std::move(header.SegmentSizes);
        std::vector<std::uint32_t> bufferCounts = std::move(header.BufferCounts);

        FABRIC_SEQUENCE_NUMBER firstSequenceNumber = header.FirstSequenceNumber;
        FABRIC_SEQUENCE_NUMBER lastSequenceNumber = header.LastSequenceNumber;
        FABRIC_SEQUENCE_NUMBER lastSequenceNumberInBatch = header.LastSequenceNumberInBatch;
        FABRIC_OPERATION_METADATA metadata = header.OperationMetadata;
        completedSequenceNumber = header.CompletedSequenceNumber;

        if (Constants::InvalidLSN == firstSequenceNumber) // received from V1 replicator
        {
            //
            // populate V1+ values, treated as batch of one
            //

            firstSequenceNumber = metadata.SequenceNumber;
            lastSequenceNumber = firstSequenceNumber;
            lastSequenceNumberInBatch = lastSequenceNumber;

            //
            // all segments belong to the same operation
            //

            bufferCounts.clear();
            bufferCounts.push_back(static_cast<std::uint32_t>(segmentSizes.size()));
        }

        if (lastSequenceNumber < firstSequenceNumber || 
            (int)bufferCounts.size() != (lastSequenceNumber - firstSequenceNumber + 1))
        {
            return false;
        }

        if (metadata.SequenceNumber != firstSequenceNumber)
        {
            return false;
        }

        std::size_t start = 0;
        std::size_t bufferStart = 0;
        int bufferIndex = 0;

        for (FABRIC_SEQUENCE_NUMBER lsn = firstSequenceNumber; lsn <= lastSequenceNumber; lsn++)
        {
            std::uint32_t bufferCount = bufferCounts[static_cast<std::uint32_t>(lsn - firstSequenceNumber)];
            std::vector<std::uint32_t> segment(bufferCount);
            if (start + bufferCount > segmentSizes.size())
            {
                return false;
            }

            std::swap_ranges(segmentSizes.begin()+start, segmentSizes.begin()+start+bufferCount, segment.begin());
            start += bufferCount;

            std::size_t totalSize = 0;
            for (auto it = segment.begin(); it != segment.end(); it++)
            {
                totalSize += *it;
            }

            ByteBuffer buffer;
            while (totalSize > 0 && bufferIndex < (int)msgBuffers.size())
            {
                auto const & chunk = msgBuffers[bufferIndex];
                if ((chunk.size() - bufferStart) > totalSize)
                {
                    buffer.insert(buffer.end(), chunk.cbegin() + bufferStart, chunk.cbegin() + bufferStart + totalSize);
                    bufferStart += totalSize;
                    totalSize = 0;
                }
                else
                {
                    buffer.insert(buffer.end(), chunk.cbegin() + bufferStart, chunk.cend());
                    totalSize -= chunk.size() - bufferStart;
                    bufferStart = 0;
                    bufferIndex++;
                }
            }

            if (totalSize > 0)
            {
                return false; // no enough data in msgBuffers
            }

            metadata.SequenceNumber = lsn;
            ComOperationCPtr operation = make_com<ComFromBytesOperation, ComOperation>(
                std::move(buffer),
                segment,
                metadata,
                header.OperationEpoch,
                ackCallback,
                lastSequenceNumberInBatch);

            batchOperation.push_back(std::move(operation));
        } // end for

        epoch = header.PrimaryEpoch;

        return true;
    }
    
    ReplicatorEventSource::Events->ReplicationHeaderMissing(L"replication header is not found in neither the header nor the body.");
    return false;
}

MessageUPtr ReplicationTransport::CreateMessageFromCopyOperation(
    ComOperationCPtr const & operation,
    std::vector<std::uint32_t> & segmentSizes)
{
    const std::wstring NullOperationTraceString(L"Null Operation");
    const std::wstring EmptyOperationTraceString(L"Empty Operation");
    MessageUPtr message;

    if (operation->IsEmpty())
    {
        message = std::make_unique<Transport::Message>();
        // Though the operation is "IsEmpty()", it means here that the underlying operation pointer is NULL.
        ReplicatorEventSource::Events->TransportSendCopyOperation(NullOperationTraceString);
    }
    else
    {
        Common::Win32ULong bufferCount;
        FABRIC_OPERATION_DATA_BUFFER const * replicaBuffers = nullptr;
        operation->GetData(&bufferCount, &replicaBuffers);

        if (bufferCount == 0)
        {
            message = std::make_unique<Transport::Message>();
            ReplicatorEventSource::Events->TransportSendCopyOperation(EmptyOperationTraceString);
        }
        else
        {
            FABRIC_SEQUENCE_NUMBER sequenceNumber = operation->SequenceNumber;

            std::vector<Common::const_buffer> buffers;

            for (std::uint32_t i = 0; i < bufferCount; ++i)
            {
                buffers.push_back(Common::const_buffer(replicaBuffers[i].Buffer, replicaBuffers[i].BufferSize));
                segmentSizes.push_back(replicaBuffers[i].BufferSize);
            }

            void * state = nullptr;
            ComOperationCPtr copy(operation);
            MoveCPtr<ComOperation> mover(std::move(copy));
            message = std::make_unique<Message>(
                buffers,
                [mover, sequenceNumber] (std::vector<Common::const_buffer> const & buffers, void *)
            {
                std::size_t size = 0;
                for (auto const & buffer : buffers)
                {
                    size += buffer.size();
                }

                ReplicatorEventSource::Events->TransportMsgCallback(
                    Constants::CopyOperationTrace,
                    sequenceNumber,
                    static_cast<std::uint64_t>(size));
            },
                state);
        }
    }

    return std::move(message);
}

MessageUPtr ReplicationTransport::CreateMessageFromCopyOperationWithHeaderInBody(
    ComOperationCPtr const & operation,
    FABRIC_REPLICA_ID replicaId,
    FABRIC_EPOCH const & epoch,
    bool isLast)
{
    MessageUPtr message;
    
    ByteBufferSPtr copyOperationHeaderInBodyBuffer;

    Common::Win32ULong bufferCount;
    FABRIC_OPERATION_DATA_BUFFER const * replicaBuffers = nullptr;
    std::vector<Common::const_buffer> buffers;
    std::vector<std::uint32_t> segmentSizes;
    
    FABRIC_SEQUENCE_NUMBER sequenceNumber;

    bool isNullOperation = false;
    bool isEmptyOperation = false;

    // Though the operation is "IsEmpty()", it means here that the underlying operation pointer is NULL.
    if (!operation->IsEmpty())
    {
        isNullOperation = true;

        operation->GetData(&bufferCount, &replicaBuffers);
        if (bufferCount != 0)
        {
            sequenceNumber = operation->SequenceNumber;

            for (std::uint32_t i = 0; i < bufferCount; ++i)
            {
                buffers.push_back(Common::const_buffer(replicaBuffers[i].Buffer, replicaBuffers[i].BufferSize));
                segmentSizes.push_back(replicaBuffers[i].BufferSize);
            }
            
            isEmptyOperation = true;
            isNullOperation = false;
        }
    }

    CopyOperationHeader copyOperationHeader(replicaId, epoch, operation->Metadata, std::move(segmentSizes), isLast);
    copyOperationHeaderInBodyBuffer = std::make_shared<ByteBuffer>();
    
    //serializing the copy operation header to bytes
    FabricSerializer::Serialize(&copyOperationHeader, *copyOperationHeaderInBodyBuffer);

    //adding the copyOperationHeader as the first buffer.
    buffers.insert(buffers.begin(), Common::const_buffer(&(*copyOperationHeaderInBodyBuffer)[0], copyOperationHeaderInBodyBuffer->size()));

    void * state = nullptr;
    ComOperationCPtr copy(operation);
    MoveCPtr<ComOperation> mover(std::move(copy));
    message = std::make_unique<Message>(
        buffers,
        [mover, sequenceNumber, isNullOperation, isEmptyOperation, copyOperationHeaderInBodyBuffer](std::vector<Common::const_buffer> const & buffers, void *)
    {
        //copyOperationHeaderInBodyBuffer is captured as its value is placed in the buffers that are sent out with the message
        //if not captured, it could be garbage collected and no correct message buffer will be sent.
        std::size_t size = 0;
        for (auto const & buffer : buffers)
        {
            size += buffer.size();
        }
        if (isNullOperation)
        {
            ReplicatorEventSource::Events->TransportSendCopyOperation(L"Null Operation");
        }
        else if (isEmptyOperation)
        {
            ReplicatorEventSource::Events->TransportSendCopyOperation(L"Empty Operation");
        }
        else
        {
            ReplicatorEventSource::Events->TransportMsgCallback(
                Constants::CopyOperationTrace,
                sequenceNumber,
                static_cast<std::uint64_t>(size));
        }
    },
        state);

    message->Headers.Add(MessageIdHeader());

    ASSERT_IF(copyOperationHeaderInBodyBuffer == nullptr, "copy operation header buffer cannot be null");
    message->Headers.Add(ReplicationOperationBodyHeader(static_cast<std::uint32_t>(copyOperationHeaderInBodyBuffer->size())));

    return std::move(message);
}

MessageUPtr ReplicationTransport::CreateCopyOperationMessage(
    ComOperationCPtr const & operation,
    FABRIC_REPLICA_ID replicaId, 
    FABRIC_EPOCH const & epoch,
    bool isLast,
    bool enableReplicationOperationHeaderInBody)
{
    if (!enableReplicationOperationHeaderInBody)
    {
        std::vector<std::uint32_t> segmentSizes;

        MessageUPtr message = CreateMessageFromCopyOperation(operation, segmentSizes);

        message->Headers.Add(MessageIdHeader());
        message->Headers.Add(CopyOperationHeader(
            replicaId,
            epoch,
            operation->Metadata,
            std::move(segmentSizes),
            isLast));

        message->SetLocalTraceContext(std::move(wformatString("{0}:{1}", TransportTraceTagPrefix::CopyOperation, operation->SequenceNumber)));

        return std::move(message);
    }
    else
    {
        MessageUPtr message = CreateMessageFromCopyOperationWithHeaderInBody(
            operation,
            replicaId,
            epoch,
            isLast);

        message->SetLocalTraceContext(std::move(wformatString("{0}:{1}", TransportTraceTagPrefix::CopyOperation, operation->SequenceNumber)));

        return std::move(message);
    }
}

bool ReplicationTransport::GetCopyOperationFromMessage(
    /* [in] */ Transport::Message & message,
    OperationAckCallback const & ackCallback,
    /* [out] */ ComOperationCPtr & operation,
    /* [out] */ FABRIC_REPLICA_ID & replicaId,
    /* [out] */ FABRIC_EPOCH & epoch,
    /* [out] */ bool & isLast)
{
    CopyOperationHeader header;
    isLast = false;

    std::vector<const_buffer> msgBuffers;
    bool isBodyValid = message.GetBody(msgBuffers);
    ASSERT_IF(!isBodyValid, "GetBody() in GetCopyOperationFromMessage failed with message status {0}", message.Status);

    bool bodyHeaderDetected = ReadInBodyOperationHeader(message, msgBuffers, header);
    
    if (bodyHeaderDetected || message.Headers.TryReadFirst(header))
    {
        FABRIC_OPERATION_METADATA metaData = header.OperationMetadata;
        if (header.IsLast)
        {
            metaData.Type = FABRIC_OPERATION_TYPE_END_OF_STREAM;
            isLast = true;
        }

        operation = make_com<ComFromBytesOperation, ComOperation>(msgBuffers, header.SegmentSizes, metaData, ackCallback, metaData.SequenceNumber);

        replicaId = header.ReplicaId;
        epoch = header.PrimaryEpoch;

        return true;
    }

    return false;
}

MessageUPtr ReplicationTransport::CreateCopyContextOperationMessage(
    ComOperationCPtr const & operation,
    bool isLast)
{
    std::vector<std::uint32_t> segmentSizes;

    MessageUPtr message = CreateMessageFromCopyOperation(operation, segmentSizes);

    message->Headers.Add(MessageIdHeader());
    message->Headers.Add(CopyContextOperationHeader(operation->Metadata, std::move(segmentSizes), isLast));

    message->SetLocalTraceContext(std::move(wformatString("{0}:{1}", TransportTraceTagPrefix::CopyContextOperation, operation->SequenceNumber)));

    return std::move(message);
}

bool ReplicationTransport::GetCopyContextOperationFromMessage(
    /* [in] */ Transport::Message & message,
    /* [out] */ ComOperationCPtr & operation,
    /* [out] */ bool & isLast)
{
    CopyContextOperationHeader header;
    isLast = false;

    if (message.Headers.TryReadFirst(header))
    {
        std::vector<const_buffer> msgBuffers;
        bool isBodyValid = message.GetBody(msgBuffers);
        ASSERT_IF(!isBodyValid, "GetBody() in GetCopyContextOperationFromMessage failed with message status {0}", message.Status);

        FABRIC_OPERATION_METADATA metaData = header.OperationMetadata;
        if (header.IsLast)
        {
            metaData.Type = FABRIC_OPERATION_TYPE_END_OF_STREAM;
            isLast = true;
        }

        operation = make_com<ComFromBytesOperation, ComOperation>(msgBuffers, header.SegmentSizes, metaData, nullptr, metaData.SequenceNumber);
        
        return true;
    }

    return false;
}

MessageUPtr ReplicationTransport::CreateStartCopyMessage(
    FABRIC_EPOCH const & epoch,
    FABRIC_REPLICA_ID replicaId,
    FABRIC_SEQUENCE_NUMBER replicationStartSequenceNumber)
{
    MessageUPtr message = std::make_unique<Transport::Message>(StartCopyMessageBody(epoch, replicaId, replicationStartSequenceNumber));

    message->Headers.Add(MessageIdHeader());

    message->SetLocalTraceContext(std::move(wformatString("{0}:{1}", TransportTraceTagPrefix::StartCopy, replicationStartSequenceNumber)));

    return std::move(message);
}

void ReplicationTransport::GetStartCopyFromMessage(
    /* [in] */ Transport::Message & message,
    /* [out] */ FABRIC_EPOCH & epoch,
    /* [out] */ FABRIC_REPLICA_ID & replicaId,
    /* [out] */ FABRIC_SEQUENCE_NUMBER & replicationStartSequenceNumber)
{
    StartCopyMessageBody body;
    bool isBodyValid = message.GetBody(body);
    ASSERT_IF(!isBodyValid, "GetBody() in GetStartCopyFromMessage failed with message status {0}", message.Status);
    epoch = body.Epoch;
    replicaId = body.ReplicaId;
    replicationStartSequenceNumber = body.ReplicationStartSequenceNumber;
}

MessageUPtr ReplicationTransport::CreateRequestAckMessage()
{
    MessageUPtr message = std::make_unique<Transport::Message>();

    message->Headers.Add(MessageIdHeader());

    message->SetLocalTraceContext(std::move(wformatString("{0}", TransportTraceTagPrefix::RequestAck)));

    return std::move(message);
}

MessageUPtr ReplicationTransport::CreateInduceFaultMessage(
    /* [in] */ FABRIC_REPLICA_ID targetReplicaId,
    /* [in] */ Common::Guid const & targetReplicaIncarnationId,
    /* [in] */ std::wstring const & reason)
{
    MessageUPtr message = std::make_unique<Transport::Message>(InduceFaultMessageBody(targetReplicaId, targetReplicaIncarnationId, reason));

    message->Headers.Add(MessageIdHeader());

    message->SetLocalTraceContext(std::move(wformatString("{0}", TransportTraceTagPrefix::InduceFault)));

    return std::move(message);
}
            
void ReplicationTransport::GetInduceFaultFromMessage(
    /* [in] */ Transport::Message & message,
    /* [out] */ FABRIC_REPLICA_ID & targetReplicaId,
    /* [out] */ Common::Guid & targetReplicaIncarnationId,
    /* [out] */ std::wstring & reason)
{
    InduceFaultMessageBody body;
    bool isBodyValid = message.GetBody(body);
    ASSERT_IF(!isBodyValid, "GetBody() in GetInduceFaultFromMessage failed with message status {0}", message.Status);
    targetReplicaId = body.TargetReplicaId;
    targetReplicaIncarnationId = body.TargetReplicaIncarnationId;
    reason = body.Reason;
}

void ReplicationTransport::GeneratePublishEndpoint(
    ReplicationEndpointId const & uniqueId,
    /* [out] */ std::wstring & outEndpoint) const
{
    Common::StringWriter writer(outEndpoint);
    writer << publishEndpoint_ << L"/" << uniqueId;
}

ErrorCode ReplicationTransport::SendMessage(
    KBuffer const & buffer,
    Guid const & partitionId,
    ISendTarget::SPtr const & receiverTarget, 
    /* [in] */ MessageUPtr && message,
    TimeSpan const & messageExpiration) const
{
    ASSERT_IF(message == nullptr, "SendMessage to {0}: null message", receiverTarget->Address());
    message->Headers.Add(buffer, true);
    UnreliableTransport::AddPartitionIdToMessageProperty(*message, partitionId);
    auto errorCode = unicastTransport_->SendOneWay(receiverTarget, std::move(message), messageExpiration);

    return this->ReturnSendMessage(errorCode, receiverTarget);
}

ErrorCode ReplicationTransport::ReturnSendMessage(
    ErrorCode const & errorCode,
    ISendTarget::SPtr const & receiverTarget) const
{
    if (!errorCode.IsSuccess())
    {
        if (errorCode.ReadValue() == ErrorCodeValue::MessageTooLarge ||
            errorCode.ReadValue() == ErrorCodeValue::ObjectClosed)
        {
            // MessageTooLarge is handled at the upper layer
            // ObjectClosed is an expected error message if there was a racing close and a send
        }
        else 
        {
            ReplicatorEventSource::Events->TransportSendMessage(
                endpoint_,
                receiverTarget->Address(),
                errorCode.ReadValue());
        }
    }

    return errorCode;
}

KBuffer::SPtr ReplicationTransport::CreateSharedHeaders(
    ReplicationEndpointId const & sendActor,
    ReplicationEndpointId const & receiverActor,
    std::wstring const & action) const
{
    auto sharedStream = KtlFabricSerializer::CreateSerializableStream();
    auto status = MessageHeaders::Serialize(*sharedStream, ReplicationFromHeader(publishEndpoint_,sendActor));
    ASSERT_IFNOT(ktl::status::succeeded(status), "Failed to serialize sendActor");
    status = MessageHeaders::Serialize(*sharedStream, ReplicationActorHeader(receiverActor));
    ASSERT_IFNOT(ktl::status::succeeded(status), "Failed to serialize receiverActor");
    status = MessageHeaders::Serialize(*sharedStream, ActionHeader(action));
    ASSERT_IFNOT(ktl::status::succeeded(status), "Failed to serialize action");
    
    KBuffer::SPtr buffer;
    status = KtlFabricSerializer::CreateKBufferFromStream(*sharedStream, buffer);
    ASSERT_IFNOT(ktl::status::succeeded(status), "Failed to create kbuffer from stream");

    return buffer;
}
