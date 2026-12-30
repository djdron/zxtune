cmake_minimum_required(VERSION 3.15 FATAL_ERROR)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(xmp-zxtune)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
message(FATAL_ERROR "XMPlay is 32-bit Windows application, so the plugin should be built for x86 only (-A Win32)")
endif()

if("${XMPLAY_SDK_ROOT}" STREQUAL "")
message(FATAL_ERROR "Unable to find the XMPlay SDK. Please set XMPLAY_SDK_ROOT to the root directory containing XMPlay SDK. Get it here: https://www.un4seen.com/xmplay.html")
elseif(NOT EXISTS "${XMPLAY_SDK_ROOT}/xmpin.h")
message(FATAL_ERROR "Unable to find the XMPlay SDK in ${XMPLAY_SDK_ROOT}")
endif()

include("../zxtune_plugin/zxtune_plugin.cmake")

add_library(xmp-zxtune MODULE ${ZXTUNE_PLUGIN_SRCS} "src/xmp_zxtune.cpp" "src/xmp_options.cpp" "src/xmp_options_page.cpp" "src/xmp_zxtune.rc" "${XMPLAY_SDK_ROOT}/xmpin.def")
target_include_directories(xmp-zxtune PRIVATE "${XMPLAY_SDK_ROOT}")
target_link_libraries(xmp-zxtune ${ZXTUNE_PLUGIN_LIBS})
set_target_properties(xmp-zxtune PROPERTIES PREFIX "")
set_property(TARGET xmp-zxtune PROPERTY FOLDER "apps")

#plays files using the plugin without XMPlay
add_executable(xmp_host EXCLUDE_FROM_ALL "test/xmp_host.cpp")
target_include_directories(xmp_host PRIVATE "${XMPLAY_SDK_ROOT}")
set_property(TARGET xmp_host PROPERTY FOLDER "tests")
