#pragma once

#include "ServiceMessageTypes.h"
#ifdef OPENSF_IMPORT_COMPONENTS
import opensf.servicemodel.storage;
#else
#include "ServiceModel/management/FileStoreService/FileState.h"
#include "ServiceModel/management/FileStoreService/StoreFileVersion.h"
#include "ServiceModel/management/FileStoreService/StoreFileInfo.h"
#include "ServiceModel/management/FileStoreService/StoreFolderInfo.h"
#include "ServiceModel/management/FileStoreService/storecontentinfo.h"
#include "ServiceModel/management/FileStoreService/UploadChunkContentDescription.h"
#endif
#include "ImageStoreBaseRequest.h"
#include "UploadRequest.h"
#include "CopyRequest.h"
#include "ListRequest.h"
#include "uploadsessionrequest.h"
#include "uploadchunkrequest.h"
#include "UploadChunkContentRequest.h"
#include "deleteuploadsessionrequest.h"
#include "createuploadsessionrequest.h"
#include "FileStoreServiceTcpMessage.h"
