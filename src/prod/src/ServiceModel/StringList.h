// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once 

namespace ServiceModel
{
    class StringList
    {
    public:
        static void ToPublicAPI(
            Common::ScopedHeap & heap,
            Common::StringCollection const& stringCollection,
            Common::ReferencePointer<FABRIC_STRING_LIST> & publicDescription);

        static Common::ErrorCode FromPublicApi(FABRIC_STRING_LIST const &publicStringList, Common::StringCollection & stringCollection);

        static void WriteTo(
            Common::TextWriter & w,
            std::wstring const & stringCollectionDescription,
            Common::StringCollection const & v);

        static std::wstring ToString(
            std::wstring const & stringCollectionDescription,
            Common::StringCollection const & v);
    };
}
