export module opensf.ktl.stream;
import std;
export import opensf.ktl.buffers;
export import opensf.ktl.coroutines;

export namespace ktl
{
    namespace io
    {
        struct KStream
        {
            static constexpr bool KIsSharedInterface = true;
            using SPtr = KSharedPtr<KStream>;
            using CSPtr = KSharedPtr<KStream const>;

            // Preserve the named virtual slots for objects implementing several shared interfaces.
            virtual std::int32_t KStream_KIfAddRef() = 0;
            virtual std::int32_t KStream_KIfRelease() = 0;
            std::int32_t KIfAddRef() { return KStream_KIfAddRef(); }
            std::int32_t KIfRelease() { return KStream_KIfRelease(); }
#if DBG
            virtual void KStream_KIfAddTrackedSPtr(LinkListEntry* link) = 0;
            virtual void KStream_KIfRemoveTrackedSPtr(LinkListEntry* link) = 0;
            void KIfAddTrackedSPtr(LinkListEntry* link) { KStream_KIfAddTrackedSPtr(link); }
            void KIfRemoveTrackedSPtr(LinkListEntry* link) { KStream_KIfRemoveTrackedSPtr(link); }
#endif

            virtual Awaitable<ktl::StatusCode> CloseAsync() = 0;

            //
            //  Read "Count" bytes from the stream into "Buffer" starting at buffer offset "OffsetIntoBuffer"
            //
            //  Parameters:
            //      Buffer - The buffer to read into.
            //      BytesRead - The total number of bytes read into Buffer.  If a read is requested at or beyond the end of the stream, BytesRead will be zero.
            //      OffsetIntoBuffer - The offset into Buffer to read into.
            //      Count - The number of bytes to read.  If 0, a length of Buffer.QuerySize() - Count will be used.
            //
            virtual Awaitable<ktl::StatusCode> ReadAsync(
                /* [in] */ KBuffer& Buffer,
                /* [out] */ std::uint32_t& BytesRead,
                /* [in] */ std::uint32_t OffsetIntoBuffer = 0,
                /* [in] */ std::uint32_t Count = 0
            ) = 0;

            //
            //  Write "Count" bytes to the stream from "Buffer" starting at buffer offset "OffsetIntoBuffer"
            //
            //  Parameters:
            //      Buffer - The buffer to write from.
            //      OffsetIntoBuffer - The offset into Buffer to write from.
            //      Count - The number of bytes to write.  If 0, a length of Buffer.QuerySize() - Count will be used.
            //
            virtual Awaitable<ktl::StatusCode> WriteAsync(
                /* [in] */ KBuffer const & Buffer,
                /* [in] */ std::uint32_t OffsetIntoBuffer = 0,
                /* [in] */ std::uint32_t Count = 0
            ) = 0;

            //
            //  If necessary, flush any buffered writes to disk.
            //
            virtual Awaitable<ktl::StatusCode> FlushAsync() = 0;

            //
            // The current position of the stream.
            //
            __declspec(property(get = GetPosition, put = SetPosition)) std::int64_t Position;
            virtual std::int64_t GetPosition() const = 0;
            virtual void SetPosition(/* [in] */ std::int64_t Position) = 0;

            //
            // The current length of the stream.
            //
            __declspec(property(get = GetLength)) std::int64_t Length;
            virtual std::int64_t GetLength() const = 0;
        };
    }
}
