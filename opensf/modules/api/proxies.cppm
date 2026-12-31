module;

#include <memory>
#include "Common/RootedObjectPointer.h"

export module opensf.api.proxies;
import std;

import opensf.common.com;

export namespace Api
{
    template<class Interface, class Proxy, class Handler>
    Common::RootedObjectPointer<Interface> CreateRootedProxy(Handler * handler)
    {
        if (!handler) { return {}; }

        Common::ComPointer<Handler> reference;
        reference.SetAndAddRef(handler);
        auto proxy = std::make_shared<Proxy>(reference);
        return {proxy.get(), proxy->CreateComponentRoot()};
    }

    template<class Interface, class Wrapper, class Proxy, class Handler>
    Common::RootedObjectPointer<Interface> UnwrapOrCreateProxy(Handler * handler, IID const & classId)
    {
        if (!handler) { return {}; }

        Common::ComPointer<Wrapper> wrapper(handler, classId);
        if (wrapper) { return wrapper->get_Impl(); }
        return CreateRootedProxy<Interface, Proxy>(handler);
    }
}
