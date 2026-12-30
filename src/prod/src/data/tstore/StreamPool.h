// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once
#include <mutex>
#include <vector>
#define STREAMPOOL_TAG 'fpCV'

namespace Data
{
   namespace TStore
   {
      //
      // Represents a pool of reusable streams.
      //
      class StreamPool :
         public KObject<StreamPool>,
         public KShared<StreamPool>
      {
         K_FORCE_SHARED(StreamPool)

      public:

         typedef KDelegate<ktl::Awaitable<ktl::io::KFileStream::SPtr>()> StreamFactoryType;

         static ktl::StatusCode
            Create(
               /* [in] */ StreamFactoryType streamFactory,
               /* [in] */ KAllocator& allocator,
               /* [out] */ StreamPool::SPtr& result,
               /* [in] */ std::uint32_t maxStreams = DefaultMaxStreams);

         //
         // Acquire a re-usable stream for exclusive use.  This will either return an existing
         // stream from the pool, or create a new one if none exist.
         //
         ktl::Awaitable<ktl::io::KFileStream::SPtr> AcquireStreamAsync();

         //
         // Return a stream to the pool, or close it when the pool cannot keep it.
         //
         ktl::Awaitable<void> StreamPool::ReleaseStreamAsync(/* [in] */ ktl::io::KFileStream& stream);
         ktl::Awaitable<void> CloseAsync();

         //
         // Exposed for testing only.
         //
         std::uint32_t Count();

      private:

         StreamPool(/* [in] */ StreamPool::StreamFactoryType streamFactory, /* [in] */ std::uint32_t maxStreams);

         static const std::uint32_t DefaultMaxStreams = 16;

         StreamFactoryType streamFactory_;
         std::vector<ktl::io::KFileStream::SPtr> streams_;
         std::uint32_t maxStreams_;
         bool dropNextStream_ = false;
         bool isClosed_ = false;
         std::mutex lock_;
      };
   }
}
