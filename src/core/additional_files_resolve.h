/**
 *
 * @file
 *
 * @brief  Additional files resolving basic algorithm interface
 *
 * @author vitamin.caig@gmail.com
 *
 **/

#pragma once

#include "module/additional_files.h"

#include "string_view.h"

namespace Module
{
  class AdditionalFilesSource
  {
  public:
    virtual ~AdditionalFilesSource() = default;

    //! @throws Error
    virtual Binary::Container::Ptr Get(StringView name) const = 0;
  };

  //! @throws Error
  void ResolveAdditionalFiles(const AdditionalFilesSource& source, const AdditionalFiles& files);

  //! Failure to get the companion is not an error
  //! @return true if the companion was found and applied
  bool ResolveCompanionFile(const AdditionalFilesSource& source, StringView moduleName, const CompanionFile& file);
}  // namespace Module
