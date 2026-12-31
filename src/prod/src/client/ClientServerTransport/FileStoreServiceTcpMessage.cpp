// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
import opensf.servicemodel.naming;
import opensf.servicemodel.storage;
#include "FileStoreMessageDeclarations.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace ClientServerTransport;

GlobalWString FileStoreServiceTcpMessage::GetStagingLocationAction = make_global<std::wstring>(L"GetStagingLocationAction");
GlobalWString FileStoreServiceTcpMessage::GetStoreLocationAction = make_global<std::wstring>(L"GetStoreLocationAction");
GlobalWString FileStoreServiceTcpMessage::GetStoreLocationsAction = make_global<std::wstring>(L"GetStoreLocationsAction");
GlobalWString FileStoreServiceTcpMessage::UploadAction = make_global<std::wstring>(L"UploadAction");
GlobalWString FileStoreServiceTcpMessage::CopyAction = make_global<std::wstring>(L"CopyAction");
GlobalWString FileStoreServiceTcpMessage::DeleteAction = make_global<std::wstring>(L"DeleteAction");
GlobalWString FileStoreServiceTcpMessage::CheckExistenceAction = make_global<std::wstring>(L"CheckExistenceAction");
GlobalWString FileStoreServiceTcpMessage::ListAction = make_global<std::wstring>(L"ListAction");
GlobalWString FileStoreServiceTcpMessage::InternalListAction = make_global<std::wstring>(L"InternalListAction");
GlobalWString FileStoreServiceTcpMessage::ListUploadSessionAction = make_global<std::wstring>(L"ListUploadSessionAction");
GlobalWString FileStoreServiceTcpMessage::CreateUploadSessionAction = make_global<std::wstring>(L"CreateUploadSessionAction");
GlobalWString FileStoreServiceTcpMessage::DeleteUploadSessionAction = make_global<std::wstring>(L"DeleteUploadSessionAction");
GlobalWString FileStoreServiceTcpMessage::UploadChunkAction = make_global<std::wstring>(L"UploadChunkAction");
GlobalWString FileStoreServiceTcpMessage::UploadChunkContentAction = make_global<std::wstring>(L"UploadChunkContentAction");
GlobalWString FileStoreServiceTcpMessage::CommitUploadSessionAction = make_global<std::wstring>(L"CommitUploadSessionAction");

const Transport::Actor::Enum FileStoreServiceTcpMessage::actor_ = Transport::Actor::FileStoreService;
