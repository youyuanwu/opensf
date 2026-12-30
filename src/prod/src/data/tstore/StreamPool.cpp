// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#include "CollectionTypes.h"

import std;
import opensf.common.tracing;

using namespace ktl;
using namespace Data::TStore;

StreamPool::StreamPool(/* [in] */ StreamPool::StreamFactoryType streamFactory, /* [in] */ std::uint32_t maxStreams)
   :streamFactory_(streamFactory),
   maxStreams_(maxStreams)
{
}

StreamPool::~StreamPool()
{
}

ktl::StatusCode StreamPool::Create(
   /* [in] */ StreamFactoryType streamFactory,
   /* [in] */ KAllocator& allocator,
   /* [out] */ StreamPool::SPtr& result,
   /* [in] */ std::uint32_t maxStreams)
{
   result = _new(STREAMPOOL_TAG, allocator) StreamPool(streamFactory, maxStreams);

   if (!result)
   {
      return STATUS_INSUFFICIENT_RESOURCES;
   }

   return STATUS_SUCCESS;
}

//
// Acquire a re-usable stream for exclusive use.  This will either return an existing
// stream from the pool, or create a new one if none exist.
//
ktl::Awaitable<ktl::io::KFileStream::SPtr> StreamPool::AcquireStreamAsync()
{
   K_LOCK_BLOCK(lock_)
   {
      if (!streams_.empty())
      {
         auto stream = std::move(streams_.back());
         streams_.pop_back();
         stream->SetPosition(0);
         co_return stream;
      }
   }

   // Create a new stream.
   ktl::io::KFileStream::SPtr stream = co_await streamFactory_();
   co_return stream;
}

ktl::Awaitable<void> StreamPool::ReleaseStreamAsync(/* [in] */ io::KFileStream& stream)
{
   io::KFileStream::SPtr streamSPtr = &stream;
   bool shouldClose = false;
   K_LOCK_BLOCK(lock_)
   {
      if (isClosed_)
      {
         shouldClose = true;
      }
      else if (streams_.size() >= maxStreams_ && dropNextStream_)
      {
         // Above the target, drop alternate returns to absorb temporary bursts.
         shouldClose = true;
         dropNextStream_ = false;
      }
      else
      {
         try
         {
            streams_.push_back(streamSPtr);
            dropNextStream_ = streams_.size() >= maxStreams_;
         }
         catch (std::bad_alloc const&) { shouldClose = true; }
      }
   }

   if (shouldClose)
   {
      // Close this stream as well.
      co_await streamSPtr->CloseAsync();
   }
}

ktl::Awaitable<void> StreamPool::CloseAsync()
{
   std::vector<io::KFileStream::SPtr> closing;
   K_LOCK_BLOCK(lock_)
   {
      isClosed_ = true;
      closing.swap(streams_);
   }

   for (auto& stream : closing)
   {
      co_await stream->CloseAsync();
   }
}


//
// Exposed for testing only.
//
std::uint32_t StreamPool::Count()
{
   std::uint32_t count = 0;
   K_LOCK_BLOCK(lock_)
   {
      count = static_cast<std::uint32_t>(streams_.size());
   }

   return count;
}
