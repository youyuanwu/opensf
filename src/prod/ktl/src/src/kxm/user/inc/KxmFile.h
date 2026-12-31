#pragma once

namespace ktl
{
    struct AsyncFileBinding;

    // Access is serialized by the owning block file.
    class KxmFile final
    {
    public:
        KxmFile() = default;
        KxmFile(KxmFile const&) = delete;
        KxmFile& operator=(KxmFile const&) = delete;
        ~KxmFile() { Close(); }
        void* Token(AsyncFileBinding const& binding);
        void Close();

    private:
        void* file_ = nullptr;
    };
}
