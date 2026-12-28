/**
 *
 * @file
 *
 * @brief  Interfaces for multitrack chiptunes with undivideable tracks (e.g. SID)
 *
 * @author vitamin.caig@gmail.com
 *
 **/

#pragma once

#include "formats/chiptune/container.h"

#include "types.h"

#include <memory>

namespace Formats::Multitrack
{
  class Container : public Chiptune::Container
  {
  public:
    using Ptr = std::shared_ptr<const Container>;

    //! @return total tracks count
    virtual uint_t TracksCount() const = 0;

    //! @brief Some formats don't store real tracks count, so part of them may be empty
    //! @return false if track shouldn't be shown
    virtual bool HasTrack(uint_t /*index*/) const
    {
      return true;
    }

    //! @return 0-based index of first track
    virtual uint_t StartTrackIndex() const = 0;
  };
}  // namespace Formats::Multitrack
