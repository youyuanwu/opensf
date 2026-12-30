module;

#include "Transport/ComponentImports.h"
#include "Transport/MessageDeclarations.h"
#include "Transport/MessageHeadersCollection.h"
#include "Transport/ClaimsMessage.h"
#include "Transport/ClientRoleHeader.h"

export module opensf.transport.messages;

export namespace Transport
{
    using ::Transport::ByteBique;
    using ::Transport::ByteBiqueRange;
    using ::Transport::ByteBiqueIterator;
    using ::Transport::EmptyByteBique;
    using ::Transport::EmptyByteBiqueRange;
    using ::Transport::BiqueRangeStream;
    using ::Transport::BiqueChunkIterator;
    using ::Transport::BiqueWriteStream;
    using ::Transport::TransportObject;
    using ::Transport::Message;
    using ::Transport::MessageId;
    using ::Transport::MessageIdHeader;
    using ::Transport::ActionHeader;
    using ::Transport::ActorHeader;
    using ::Transport::ClientAuthHeader;
    using ::Transport::ClientRoleHeader;
    using ::Transport::IdempotentHeader;
    using ::Transport::IpcHeader;
    using ::Transport::RequestInstanceHeader;
    using ::Transport::MessageUPtr;
    using ::Transport::SendStatusCallback;
    using ::Transport::BufferIterator;
    using ::Transport::MessageHeaders;
    using ::Transport::MessageHeaderSize;
    using ::Transport::MessageHeadersCollection;
    using ::Transport::ExpectsReplyHeader;
    using ::Transport::FabricActivityHeader;
    using ::Transport::FaultHeader;
    using ::Transport::ForwardMessageHeader;
    using ::Transport::HighPriorityHeader;
    using ::Transport::RelatesToHeader;
    using ::Transport::RetryHeader;
    using ::Transport::TimeoutHeader;
    using ::Transport::UncorrelatedReplyHeader;
    using ::Transport::ClaimsMessage;
}
