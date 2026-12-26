# Qt's Android TLS loader resolves libssl_3.so and libcrypto_3.so.
# Build the pinned LTS sources for the same ABI and API as the player.
include(ExternalProject)
find_package(Perl REQUIRED)
find_program(link_make NAMES gmake make REQUIRED)
set(link_arch_arm64-v8a arm64)
set(link_arch_armeabi-v7a arm)
set(link_arch_x86 x86)
set(link_arch_x86_64 x86_64)
set(link_arch "${link_arch_${CMAKE_ANDROID_ARCH_ABI}}")
if(NOT link_arch)
    message(FATAL_ERROR "Unsupported Android OpenSSL ABI")
endif()
set(link_tls "${CMAKE_BINARY_DIR}/link-tls")
file(MAKE_DIRECTORY "${link_tls}/include")
get_filename_component(link_bin "${CMAKE_C_COMPILER}" DIRECTORY)
if(NOT link_bin)
    get_filename_component(link_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
endif()
set(link_env ${CMAKE_COMMAND} -E env "ANDROID_NDK_ROOT=${CMAKE_ANDROID_NDK}" "PATH=${link_bin}:$ENV{PATH}")
ExternalProject_Add(LinkTLS
    URL https://github.com/openssl/openssl/releases/download/openssl-3.5.10/openssl-3.5.10.tar.gz
    URL_HASH SHA256=809c73022dfbda5dc7c6c6908cb838d59cbbace61c02f4e6b5cbf0b3c456ca03
    SOURCE_DIR "${link_tls}"
    BUILD_IN_SOURCE ON
    PATCH_COMMAND ${CMAKE_COMMAND} -P "${CMAKE_CURRENT_LIST_DIR}/AndroidTLSNames.cmake"
    CONFIGURE_COMMAND ${link_env} ${PERL_EXECUTABLE} Configure android-${link_arch}
        shared no-tests no-apps no-docs no-legacy -D__ANDROID_API__=28 -Wl,-z,max-page-size=16384
    BUILD_COMMAND ${link_env} ${link_make} -j3 build_libs
    BUILD_BYPRODUCTS "${link_tls}/libcrypto_3.so" "${link_tls}/libssl_3.so"
    INSTALL_COMMAND "")
add_library(OpenSSL::Crypto SHARED IMPORTED)
set_target_properties(OpenSSL::Crypto PROPERTIES
    IMPORTED_LOCATION "${link_tls}/libcrypto_3.so"
    INTERFACE_INCLUDE_DIRECTORIES "${link_tls}/include")
add_dependencies(OpenSSL::Crypto LinkTLS)
