// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

import std;
import opensf.common.formatting;
import opensf.hosting.ipc;

using namespace Common;

using namespace Hosting2;

DeleteFolderRequest::DeleteFolderRequest() 
    : nodeId_(),
    appFolders_()
{
}

DeleteFolderRequest::DeleteFolderRequest(
    std::wstring const & nodeId,
    std::vector<std::wstring> const & appInstanceFolders)
    : nodeId_(nodeId),
    appFolders_(appInstanceFolders)
{
}

void DeleteFolderRequest::WriteTo(TextWriter & w, FormatOptions const &) const
{
    w.Write("DeleteFolderRequest { ");
    w.Write("NodeId = {0}", nodeId_);
    for (auto iter = appFolders_.begin(); iter != appFolders_.end(); ++iter)
    {
        w.Write("ApplicationFolder = {0}", (*iter));
    }
    w.Write("}");
}
