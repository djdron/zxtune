project(libmodule)

include_directories("../../3rdparty/mgba/include")
include_directories("../../3rdparty/sidplayfp/src")

add_definitions(-DBUILDING_STATIC -DHAVE_STDINT_H)

file(GLOB SRCS_CXX "players/*.cpp" "players/aym/*.cpp" "players/dac/*.cpp" "players/external/*.cpp" "players/external/sid/*.cpp" "players/multitrack/*.cpp" "players/saa/*.cpp" "players/tfm/*.cpp" "players/xsf/*.cpp")
file(GLOB SRCS_H "*.h" "players/*.h" "players/aym/*.h" "players/dac/*.h" "players/external/*.h" "players/external/sid/*.h" "players/multitrack/*.h" "players/saa/*.h" "players/tfm/*.h" "players/xsf/*.h")

#streamed music formats are not used
list(FILTER SRCS_CXX EXCLUDE REGEX "/external/(flac|mp3|ogg|vgmstream|wav)\\.cpp$")

add_library(module ${SRCS_CXX} ${SRCS_H})
set_property(TARGET module PROPERTY FOLDER "module")
