#pragma once

#include <functional>
#include <memory>

namespace Common
{
    class AsyncOperation;
    typedef std::shared_ptr<AsyncOperation> AsyncOperationSPtr;
    typedef std::function<void(AsyncOperationSPtr const &)> AsyncCallback;
}
