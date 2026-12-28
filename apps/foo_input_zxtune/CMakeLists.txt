cmake_minimum_required(VERSION 3.15 FATAL_ERROR)

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(foo_input_zxtune)

if("${FOOBAR_SDK_ROOT}" STREQUAL "")
message(FATAL_ERROR "Unable to find the foobar2000 SDK. Please set FOOBAR_SDK_ROOT to the root directory containing foobar2000 SDK. Get it here: http://www.foobar2000.org/SDK")
elseif(NOT EXISTS "${FOOBAR_SDK_ROOT}/foobar2000/SDK/foobar2000.h")
message(FATAL_ERROR "Unable to find the foobar2000 SDK in ${FOOBAR_SDK_ROOT}")
else()
include_directories("${FOOBAR_SDK_ROOT}")
include_directories("${FOOBAR_SDK_ROOT}/foobar2000")
endif()

#configuration of foobar2000 SDK libraries to link release build with
#windows: static runtime is used, so it's "Release-Static" (available since SDK 2026-09-16)
if(WIN32)
set(FOOBAR_SDK_CONFIG_DEFAULT "Release-Static")
else()
set(FOOBAR_SDK_CONFIG_DEFAULT "Release")
endif()
set(FOOBAR_SDK_CONFIG "${FOOBAR_SDK_CONFIG_DEFAULT}" CACHE STRING "foobar2000 SDK libraries release configuration")

if(WIN32)
if("${WTL_ROOT}" STREQUAL "")
message(FATAL_ERROR "Unable to find WTL. Please set WTL_ROOT to the root directory containing WTL. Get it here: http://wtl.sourceforge.net/")
elseif(NOT EXISTS "${WTL_ROOT}/Include/atlapp.h")
message(FATAL_ERROR "Unable to find WTL in ${WTL_ROOT}")
else()
include_directories("${WTL_ROOT}/Include")
endif()
endif(WIN32)

if(UNIX AND NOT APPLE)
add_compile_options($<$<COMPILE_LANGUAGE:CXX>:-stdlib=libc++>)
add_link_options(-stdlib=libc++)
if(NOT CMAKE_BUILD_TYPE)
set(CMAKE_BUILD_TYPE Release)
endif()
#c68k from 3rdparty/ht takes forever with -O3
set(CMAKE_C_FLAGS_RELEASE "-O1 -DNDEBUG")
set(CMAKE_CXX_FLAGS_RELEASE "-O1 -DNDEBUG")
endif()

include("../zxtune_plugin/zxtune_plugin.cmake")

file(GLOB SRCS_CXX "src/*.cpp")
file(GLOB SRCS_H "src/*.h")

#there is no foobar2000 for Linux, only the test host is built
if(UNIX AND NOT APPLE)
include("test/foo_host.cmake")
return()
endif()

if(WIN32)

if(CMAKE_GENERATOR_PLATFORM STREQUAL "ARM64EC")
set(ARCH "ARM64EC/")
set(ARCH2 "-ARM64EC")
elseif(CMAKE_SIZEOF_VOID_P EQUAL 8)
set(ARCH "x64/")
set(ARCH2 "-x64")
else()
set(ARCH "")
set(ARCH2 "-Win32")
endif()

set(FOOBAR_SDK_LIBRARIES
	optimized "${FOOBAR_SDK_ROOT}/foobar2000/SDK/${ARCH}${FOOBAR_SDK_CONFIG}/foobar2000_SDK.lib"
	optimized "${FOOBAR_SDK_ROOT}/foobar2000/foobar2000_component_client/${ARCH}${FOOBAR_SDK_CONFIG}/foobar2000_component_client.lib"
	optimized "${FOOBAR_SDK_ROOT}/foobar2000/helpers/${ARCH}${FOOBAR_SDK_CONFIG}/foobar2000_sdk_helpers.lib"
	optimized "${FOOBAR_SDK_ROOT}/foobar2000/shared/shared${ARCH2}.lib"
	optimized "${FOOBAR_SDK_ROOT}/pfc/${ARCH}${FOOBAR_SDK_CONFIG}/pfc.lib"
	optimized "${FOOBAR_SDK_ROOT}/libPPUI/${ARCH}${FOOBAR_SDK_CONFIG}/libPPUI.lib"
	debug "${FOOBAR_SDK_ROOT}/foobar2000/SDK/${ARCH}Debug/foobar2000_SDK.lib"
	debug "${FOOBAR_SDK_ROOT}/foobar2000/foobar2000_component_client/${ARCH}Debug/foobar2000_component_client.lib"
	debug "${FOOBAR_SDK_ROOT}/foobar2000/helpers/${ARCH}Debug/foobar2000_sdk_helpers.lib"
	debug "${FOOBAR_SDK_ROOT}/foobar2000/shared/shared${ARCH2}.lib"
	debug "${FOOBAR_SDK_ROOT}/pfc/${ARCH}Debug/pfc.lib"
	debug "${FOOBAR_SDK_ROOT}/libPPUI/${ARCH}Debug/libPPUI.lib"
)

file(GLOB SRCS_WIN32 "src/win32/*.h" "src/win32/*.cpp")
file(GLOB RES_WIN32 "src/win32/*.rc")

elseif(APPLE)

#library is renamed in SDK 2026-09-16+
file(STRINGS "${FOOBAR_SDK_ROOT}/pfc/pfc.xcodeproj/project.pbxproj" PFC_MAC_TARGET REGEX "libpfc-Mac\\.a")
if(PFC_MAC_TARGET)
set(PFC_LIB "pfc-Mac")
else()
set(PFC_LIB "pfc")
endif()

set(FOOBAR_SDK_LIBRARIES
	optimized "${FOOBAR_SDK_ROOT}/foobar2000/SDK/build/${FOOBAR_SDK_CONFIG}/libfoobar2000_SDK.a"
	optimized "${FOOBAR_SDK_ROOT}/foobar2000/foobar2000_component_client/build/${FOOBAR_SDK_CONFIG}/libfoobar2000_component_client.a"
	optimized "${FOOBAR_SDK_ROOT}/foobar2000/helpers/build/${FOOBAR_SDK_CONFIG}/libfoobar2000_SDK_helpers.a"
	optimized "${FOOBAR_SDK_ROOT}/foobar2000/shared/build/${FOOBAR_SDK_CONFIG}/libshared.a"
	optimized "${FOOBAR_SDK_ROOT}/pfc/build/${FOOBAR_SDK_CONFIG}/lib${PFC_LIB}.a"
	debug "${FOOBAR_SDK_ROOT}/foobar2000/SDK/build/Debug/libfoobar2000_SDK.a"
	debug "${FOOBAR_SDK_ROOT}/foobar2000/foobar2000_component_client/build/Debug/libfoobar2000_component_client.a"
	debug "${FOOBAR_SDK_ROOT}/foobar2000/helpers/build/Debug/libfoobar2000_SDK_helpers.a"
	debug "${FOOBAR_SDK_ROOT}/foobar2000/shared/build/Debug/libshared.a"
	debug "${FOOBAR_SDK_ROOT}/pfc/build/Debug/lib${PFC_LIB}.a"
)

file(GLOB SRCS_MAC "src/mac/*.h" "src/mac/*.mm")
file(GLOB RES_MAC "src/mac/*.xib")

endif(WIN32)

add_library(foo_input_zxtune MODULE ${ZXTUNE_PLUGIN_SRCS} ${SRCS_CXX} ${SRCS_H} ${SRCS_WIN32} ${RES_WIN32} ${SRCS_MAC} ${RES_MAC})
target_link_libraries(foo_input_zxtune ${ZXTUNE_PLUGIN_LIBS} ${FOOBAR_SDK_LIBRARIES})

if(CMAKE_GENERATOR_PLATFORM STREQUAL "ARM64EC")
target_compile_options(foo_input_zxtune PRIVATE "/FI${CMAKE_CURRENT_SOURCE_DIR}/src/win32/arm64ec_compat.h")
endif()

if(APPLE)
set(CMAKE_OSX_DEPLOYMENT_TARGET 11.0)
target_link_libraries(foo_input_zxtune "-framework CoreFoundation" "-framework Cocoa")
set_target_properties(${PROJECT_NAME} PROPERTIES
	BUNDLE True
	BUNDLE_EXTENSION component
	MACOSX_BUNDLE_BUNDLE_NAME foo_input_zxtune
	MACOSX_BUNDLE_BUNDLE_VERSION 0.0.11
	MACOSX_BUNDLE_GUI_IDENTIFIER com.djdron.foo-input-zxtune
	MACOSX_BUNDLE_ICON_FILE AppIcon
	MACOSX_BUNDLE_SHORT_VERSION_STRING "0.0.11"
	RESOURCE "${RES_MAC}"
	XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY ""
	XCODE_ATTRIBUTE_CODE_SIGNING_REQUIRED NO
	XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.djdron.foo-input-zxtune"
)
endif(APPLE)
set_property(TARGET foo_input_zxtune PROPERTY FOLDER "apps")
