// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "Transport/ComponentImports.h"
import opensf.servicemodel.naming;
import opensf.servicemodel.storage;
#include "FileStoreMessageDeclarations.h"
#include "ListReply.h"

import std;
import opensf.common.tracing;

using namespace Common;
using namespace Management::FileStoreService;

ListReply::ListReply()
    : files_()
    , folders_()
    , primaryStoreShareLocation_()
    , continuationToken_()
{
}

ListReply::ListReply(
    std::vector<StoreFileInfo> const & files,
    std::vector<StoreFolderInfo> const & folders,
    std::wstring const & primaryStoreShareLocation)
    : files_(files)
    , folders_(folders)
    , primaryStoreShareLocation_(primaryStoreShareLocation)
    , continuationToken_()
{
}

ListReply::ListReply(
    std::vector<StoreFileInfo> && files,
    std::vector<StoreFolderInfo> && folders,
    std::wstring const & primaryStoreShareLocation)
    : files_(std::move(files))
    , folders_(std::move(folders))
    , primaryStoreShareLocation_(primaryStoreShareLocation)
    , continuationToken_()
{
}

ListReply::ListReply(
    std::vector<StoreFileInfo> const & files,
    std::vector<StoreFolderInfo> const & folders,
    std::wstring const & primaryStoreShareLocation,
    std::wstring const & continuationToken)
    : files_(files)
    , folders_(folders)
    , primaryStoreShareLocation_(primaryStoreShareLocation)
    , continuationToken_(continuationToken)
{
}

ListReply::ListReply(
    std::vector<StoreFileInfo> && files,
    std::vector<StoreFolderInfo> && folders,
    std::wstring const & primaryStoreShareLocation,
    std::wstring && continuationToken)
    : files_(std::move(files))
    , folders_(std::move(folders))
    , primaryStoreShareLocation_(primaryStoreShareLocation)
    , continuationToken_(std::move(continuationToken))
{
}
