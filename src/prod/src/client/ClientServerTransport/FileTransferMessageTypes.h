#pragma once

#include "ServiceMessageTypes.h"
#ifdef OPENSF_IMPORT_COMPONENTS
import opensf.servicemodel.storage;
#else
#include "ServiceModel/management/FileStoreService/StoreFileVersion.h"
#endif
#include "ClientProtocolVersionHeader.h"
#include "ClientOperationFailureMessageBody.h"
#include "FileDownloadMessageBody.h"
#include "FileSequenceHeader.h"
#include "FileUploadCreateRequestHeader.h"
#include "FileUploadRequestHeader.h"
#include "FileTransferTcpMessage.h"
