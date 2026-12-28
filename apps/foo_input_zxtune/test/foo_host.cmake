#plays files using the component without foobar2000, Linux only
#foobar2000 SDK has no Linux build, so the needed part of it is compiled here
#Debian/Ubuntu packages: clang libc++-dev libc++abi-dev cmake ninja-build

if(NOT "${CMAKE_CXX_COMPILER_ID}" STREQUAL "Clang")
message(FATAL_ERROR "Clang is required: -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++")
endif()

file(GLOB SRCS_SDK
	"${FOOBAR_SDK_ROOT}/foobar2000/SDK/*.cpp"
	"${FOOBAR_SDK_ROOT}/foobar2000/foobar2000_component_client/*.cpp"
	"${FOOBAR_SDK_ROOT}/foobar2000/shared/audio_math.cpp"
	"${FOOBAR_SDK_ROOT}/foobar2000/shared/shared-nix.cpp"
	"${FOOBAR_SDK_ROOT}/pfc/*.cpp"
)
list(FILTER SRCS_SDK EXCLUDE REGEX "/(stdafx|win-objects|win32_op)\\.cpp$")

add_library(foobar2000_sdk STATIC EXCLUDE_FROM_ALL ${SRCS_SDK})
target_compile_options(foobar2000_sdk PRIVATE -w)

add_executable(foo_host "${CMAKE_CURRENT_LIST_DIR}/foo_host.cpp" ${ZXTUNE_PLUGIN_SRCS} ${SRCS_CXX} ${SRCS_H})
target_compile_options(foo_host PRIVATE -w)
find_package(Threads REQUIRED)
#foo_host.cpp replaces one function of SDK, the first definition is used
target_link_libraries(foo_host -Wl,-z,muldefs -Wl,--start-group ${ZXTUNE_PLUGIN_LIBS} foobar2000_sdk -Wl,--end-group Threads::Threads)
