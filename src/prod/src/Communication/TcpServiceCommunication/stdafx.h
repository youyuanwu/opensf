// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#include "Common/Common.h"
#include "FabricServiceCommunication_.h"
#include "FabricTransport_.h"

#ifdef PLATFORM_UNIX
namespace AccessControl { class FabricAcl; }
namespace ServiceModel { class Claim; }

#include "ServiceModel/transport/SecurityProvider.h"
#include "ServiceModel/transport/ProtectionLevel.h"
#include "ServiceModel/transport/RoleMask.h"
#include "ServiceModel/transport/SecuritySettings.h"
#include "ServiceModel/transport/ClaimsRetrievalMetadata.h"

#include "Transport/TransportFwd.h"
#include "Transport/ConstCharPtrLess.h"
#include "Transport/Constants.h"
#include "Transport/MessageHeaderId.h"
#include "Transport/MessageHeader.h"
#include "Transport/Actor.h"
#include "Transport/ActorHeader.h"
#include "Transport/ActionHeader.h"
#include "Transport/MessageId.h"
#include "Transport/MessageIdHeader.h"
#include "Transport/ExpectsReplyHeader.h"
#include "Transport/RelatesToHeader.h"
#include "Transport/TimeoutHeader.h"
#include "Transport/RetryHeader.h"
#include "Transport/FabricActivityHeader.h"
#include "Transport/FaultHeader.h"
#include "Transport/UncorrelatedReplyHeader.h"
#include "Transport/HighPriorityHeader.h"
#include "Transport/ByteBique.h"
#include "Transport/BiqueChunkIterator.h"
#include "Transport/BiqueRangeStream.h"
#include "Transport/BiqueWriteStream.h"
#include "Transport/MessageHeaders.h"
#include "Transport/MessageHeadersCollection.h"
#include "Transport/Message.h"
#include "Transport/TransportSecurity.h"
#include "Transport/TransportFlags.h"
#include "Transport/TransportPriority.h"
#include "Transport/ISendTarget.h"
#include "Transport/RequestTable.h"
#include "Transport/IDatagramTransport.h"
#include "Transport/RequestReply.h"
#include "Transport/ReceiverContext.h"
#include "Transport/DemuxerT.h"
#include "Transport/Demuxer.h"
#include "Transport/DatagramTransportFactory.h"
#else
#include "Transport/Transport.h"
#endif

#include "TcpClientServerPointers.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/ICommunicationMessageSender.h"
#include "api/definitions/IClientConnection.h"
#include "api/definitions/IServiceCommunicationMessageHandler.h"
#include "api/definitions/IServiceCommunicationTransport.h"
#include "api/definitions/IServiceCommunicationListenerFactory.h"
#include "api/definitions/IServiceConnectionEventHandler.h"
#include "api/definitions/IServiceConnectionHandler.h"
#include "api/definitions/IServiceCommunicationClient.h"
#include "api/definitions/IServiceCommunicationListener.h"
#include "api/definitions/IServiceCommunicationClientFactory.h"
