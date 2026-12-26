// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

module;

#include <FabricRuntime.h>
#include "Common/ComUnknownBase.h"
#include "Common/DateTime.h"
#include "api/definitions/InterfacePointers.h"
#include "api/definitions/IStoreItemMetadata.h"
#include "api/definitions/IStoreItem.h"
#include "api/wrappers/ComKeyValueStoreItemResult.h"

module opensf.api.store;

import std;

namespace Api
{
    // {ad8dc553-d57d-43f8-8b1c-83d4738825f5}
    static const GUID CLSID_ComKeyValueStoreNotification =
    {0xad8dc553,0xd57d,0x43f8,{0x8b,0x1c,0x83,0xd4,0x73,0x88,0x25,0xf5}};

    class ComKeyValueStoreNotification :
        public IFabricKeyValueStoreNotification,
        private ComKeyValueStoreItemResult
    {
        DENY_COPY(ComKeyValueStoreNotification)

        BEGIN_COM_INTERFACE_LIST(ComKeyValueStoreNotification)
            COM_INTERFACE_ITEM(IID_IUnknown, IFabricKeyValueStoreNotification)
            COM_INTERFACE_ITEM(IID_IFabricKeyValueStoreNotification, IFabricKeyValueStoreNotification)
            COM_INTERFACE_ITEM(CLSID_ComKeyValueStoreNotification, ComKeyValueStoreNotification)
            COM_DELEGATE_TO_BASE_ITEM(ComKeyValueStoreItemResult)
        END_COM_INTERFACE_LIST()

    public:
        ComKeyValueStoreNotification(IStoreItemPtr const & impl);
        virtual ~ComKeyValueStoreNotification();

        IStoreItemPtr const & get_Impl() const { return impl_; }

        //
        // IFabricKeyValueStoreNotification methods
        //
        const FABRIC_KEY_VALUE_STORE_ITEM *STDMETHODCALLTYPE get_Item( void);

        BOOLEAN STDMETHODCALLTYPE IsDelete();

    private:
        IStoreItemPtr impl_;
    };
}

using namespace std;
using namespace Common;
using namespace Api;

ComPointer<IFabricKeyValueStoreNotification> Api::CreateNotification(
    IStoreItemPtr const & impl)
{
    return make_com<ComKeyValueStoreNotification, IFabricKeyValueStoreNotification>(impl);
}

// ********************************************************************************************************************
// ComKeyValueStoreNotification::ComKeyValueStoreNotification Implementation
//

ComKeyValueStoreNotification::ComKeyValueStoreNotification(IStoreItemPtr const & impl)
    : IFabricKeyValueStoreNotification(),
    ComKeyValueStoreItemResult(impl->ToKeyValueItem()),
    impl_(impl)
{
}

ComKeyValueStoreNotification::~ComKeyValueStoreNotification()
{
}

const FABRIC_KEY_VALUE_STORE_ITEM * ComKeyValueStoreNotification::get_Item( void)
{
    return ComKeyValueStoreItemResult::get_Item();
}

BOOLEAN ComKeyValueStoreNotification::IsDelete()
{
    return impl_->IsDelete() ? TRUE : FALSE;
}
