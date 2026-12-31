#include <ktl.h>
#include "KXMUKApi.h"
#include "KxmFile.h"

import std;

namespace ktl
{
    void* KxmFile::Token(AsyncFileBinding const& binding)
    {
        if (!file_)
        {
            auto handle = KXMFileHandle::Create();
            if (!handle) { return nullptr; }
            handle->SetFile(binding);
            handle->SetOpen();
            file_ = handle.Detach();
        }
        return file_;
    }

    void KxmFile::Close()
    {
        if (file_) { ResolveFile(std::exchange(file_, nullptr))->Close(); }
    }
}
