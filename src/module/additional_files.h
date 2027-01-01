/**
 *
 * @file
 *
 * @brief  Module::Holder extension for additional files operating
 *
 * @author vitamin.caig@gmail.com
 *
 **/

#pragma once

#include "binary/container.h"
#include "strings/array.h"

#include "string_view.h"

namespace Module
{
  class AdditionalFiles
  {
  public:
    virtual Strings::Array Enumerate() const = 0;
    virtual void Resolve(StringView name, Binary::Container::Ptr data) = 0;
  };

  //! Optional file with the name of the module file and some suffix, module can be played without it
  class CompanionFile
  {
  public:
    virtual ~CompanionFile() = default;

    //! Suffixes to try, in order of preference
    virtual Strings::Array GetCompanionSuffixes() const = 0;
    //! @return false if data is not suitable and the next suffix should be tried
    virtual bool SetCompanion(Binary::Container::Ptr data) = 0;
  };
}  // namespace Module
