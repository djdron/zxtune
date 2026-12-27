project(libformats_packed)

file(GLOB SRCS_CXX "archives/*.cpp" "common/*.cpp" "decompilers/*.cpp" "images/*.cpp" "snapshots/*.cpp" "zx/*.cpp")
file(GLOB SRCS_H "*.h" "common/*.h" "images/*.h" "zx/*.h")

add_library(formats_packed ${SRCS_CXX} ${SRCS_H})
set_property(TARGET formats_packed PROPERTY FOLDER "formats")
