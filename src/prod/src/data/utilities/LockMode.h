// ------------------------------------------------------------
// Copyright (c) Microsoft Corporation.  All rights reserved.
// Licensed under the MIT License (MIT). See License.txt in the repo root for license information.
// ------------------------------------------------------------

#pragma once

#define LOCK_MODE_TAG 'mmLI'

namespace Data
{
   namespace Utilities
   {
      namespace LockMode
      {
         enum Enum : std::uint32_t
         {
            Free,
            Shared,
            Exclusive,
            Update
            //IntentShared
         };
      }

   }
}
