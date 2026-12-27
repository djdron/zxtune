project(libcore_plugins_players)

file(GLOB SRCS_CXX "*.cpp" "ay/*.cpp" "dac/*.cpp" "external/*.cpp" "multi/*.cpp" "saa/*.cpp" "tfm/*.cpp" "xsf/*.cpp")
file(GLOB SRCS_H "*.h" "multi/*.h")

#streamed music formats are not used
list(FILTER SRCS_CXX EXCLUDE REGEX "/external/(flac_supp|mp3_supp|ogg_supp|vgmstream_base|wav_supp)\\.cpp$")

add_library(core_plugins_players ${SRCS_CXX} ${SRCS_H})
set_property(TARGET core_plugins_players PROPERTY FOLDER "core")
