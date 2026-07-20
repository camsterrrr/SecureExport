cmake_minimum_required(VERSION 3.10)

project(SecureExport)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(
    SecureExport 
    src/main.cpp
    src/encoder.cpp
)


# libqrencode
find_path(QRENCODE_INCLUDE_DIR NAMES qrencode.h)
find_library(QRENE_LIBRARY_RELEASE qrencode)
find_library(QRENCODE_LIBRARY_DEBUG qrencoded)
set(QRENCODE_LIBRARIES ${QRENCODE_LIBRARY_RELEASE} debug ${QRENCODE_LIBRARY_DEBUG})
target_include_directories(SecureExport PRIVATE ${QRENCODE_INCLUDE_DIR})
target_link_libraries(SecureExport PRIVATE ${QRENCODE_LIBRARIES})

# spdlog
find_package(spdlog CONFIG REQUIRED)
target_link_libraries(SecureExport PRIVATE spdlog::spdlog_header_only)

# argparse
find_package(argparse CONFIG REQUIRED)
target_link_libraries(SecureExport PRIVATE argparse::argparse)

# zlib
find_package(ZLIB REQUIRED)
target_link_libraries(SecureExport PRIVATE ZLIB::ZLIB)

# libpng
find_package(PNG REQUIRED)
target_link_libraries(SecureExport PRIVATE PNG::PNG)

# openssl
find_package(OpenSSL REQUIRED)
target_link_libraries(SecureExport PRIVATE OpenSSL::SSL)
target_link_libraries(SecureExport PRIVATE OpenSSL::Crypto)