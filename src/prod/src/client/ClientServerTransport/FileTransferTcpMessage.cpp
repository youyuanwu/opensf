// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
import opensf.servicemodel.naming;
import opensf.servicemodel.storage;
#include "FileTransferMessageDeclarations.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Transport;
using namespace ServiceModel;
using namespace SystemServices;
using namespace ClientServerTransport;

GlobalWString FileTransferTcpMessage::FileContentAction = make_global<std::wstring>(L"FileContent");
GlobalWString FileTransferTcpMessage::FileDownloadAction = make_global<std::wstring>(L"FileDownload");
GlobalWString FileTransferTcpMessage::ClientOperationSuccessAction = make_global<std::wstring>(L"ClientOperationSuccess");
GlobalWString FileTransferTcpMessage::ClientOperationFailureAction = make_global<std::wstring>(L"ClientOperationFailure");
GlobalWString FileTransferTcpMessage::FileCreateAction = make_global<std::wstring>(L"FileCreate");
GlobalWString FileTransferTcpMessage::FileUploadCommitAction = make_global<std::wstring>(L"FileUploadCommit");
GlobalWString FileTransferTcpMessage::FileUploadCommitAckAction = make_global<std::wstring>(L"FileUploadCommitAck");
GlobalWString FileTransferTcpMessage::FileUploadDeleteSessionAction = make_global<std::wstring>(L"FileUploadDeleteSession");

