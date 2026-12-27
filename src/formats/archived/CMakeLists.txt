project(libformats_archived)

file(GLOB SRCS_CXX "generic/*.cpp" "other/*.cpp" "trdos/*.cpp")
file(GLOB SRCS_H "*.h" "generic/*.h" "other/*.h" "trdos/*.h")

#upstream is built with unsigned char, rar.cpp requires it explicitly
if(MSVC)
set_source_files_properties("generic/rar.cpp" PROPERTIES COMPILE_OPTIONS "/J")
else()
set_source_files_properties("generic/rar.cpp" PROPERTIES COMPILE_OPTIONS "-funsigned-char")
endif()

add_library(formats_archived ${SRCS_CXX} ${SRCS_H})
set_property(TARGET formats_archived PROPERTY FOLDER "formats")
