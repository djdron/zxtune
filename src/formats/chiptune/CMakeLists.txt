project(libformats_chiptune)

file(GLOB SRCS_CXX "common/*.cpp" "aym/*.cpp" "digital/*.cpp" "emulation/*.cpp" "fm/*.cpp" "multidevice/*.cpp" "saa/*.cpp")
file(GLOB SRCS_H "*.h" "common/*.h" "aym/*.h" "digital/*.h" "emulation/*.h" "fm/*.h" "multidevice/*.h" "saa/*.h")

add_library(formats_chiptune ${SRCS_CXX} ${SRCS_H})
set_property(TARGET formats_chiptune PROPERTY FOLDER "formats")
