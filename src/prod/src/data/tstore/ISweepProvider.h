//-----------------------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
//-----------------------------------------------------------------------------

#pragma once

namespace Data
{
   namespace TStore
   {
      struct ISweepProvider
      {
         K_SHARED_INTERFACE(ISweepProvider)

      public:
         virtual std::int64_t GetMemorySize() = 0;

         virtual std::int64_t GetEstimatedKeySize() = 0;
      };
   }
}
