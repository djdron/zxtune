/**
 *
 * @file
 *
 * @brief  KSS tracks search interface
 *
 **/

#pragma once

#include "binary/view.h"

#include "types.h"

#include <vector>

namespace Module::GME
{
  const uint_t MAX_KSS_TRACKS = 256;

  //! @brief KSCC files don't store tracks count, so find audible and different ones
  //! @return Flags for every track
  std::vector<bool> FindKssTracks(Binary::View data);
}  // namespace Module::GME
