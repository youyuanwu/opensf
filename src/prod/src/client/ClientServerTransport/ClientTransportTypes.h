#pragma once

#ifdef OPENSF_IMPORT_COMPONENTS
import opensf.servicemodel.naming;
#else
#include "Common/ComponentRoot.h"
#include "Common/FabricComponent.h"
#include "Common/RootedObject.h"
#include "Common/TimedAsyncOperation.h"
#endif
#include "Transport/DatagramTypes.h"
#include "Transport/MessageTypes.h"
#include "Transport/Demuxer.h"
#include "Transport/RequestReply.h"
#include "Transport/DuplexRequestReply.h"
#include "Transport/TransportSecurity.h"
#ifndef OPENSF_IMPORT_COMPONENTS
#include "ServiceModel/ClientServerMessageBody.h"
#endif
#include "Naming/INamingMessageProcessor.h"
#include "ClientServerRequestMessage.h"
#include "ClientServerReplyMessage.h"
#include "IClientServerTransport.h"
#include "ClientServerTcpTransport.h"
#include "ClientServerPassThroughTransport.h"
#include "PassThroughReceiverContext.h"
#include "PassThroughSendTarget.h"
