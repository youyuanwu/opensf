module;

#include "Transport/ComponentImports.h"
#include "Transport/MessageDeclarations.h"
#include "client/ClientServerTransport/ClientProtocolVersionHeader.h"
#include "client/ClientServerTransport/FileUploadCreateRequestHeader.h"

export module opensf.client.protocol;

export namespace ClientServerTransport { using ::ClientServerTransport::ClientProtocolVersionHeader; }
export namespace Naming { using ::Naming::FileUploadCreateRequestHeader; }
