cmake_minimum_required(VERSION 3.20)
project(ocr C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)   # pour clangd / ton éditeur

option(OCR_SANITIZE "Build with AddressSanitizer" ON)
option(OCR_TESTS "Build the unit tests" ON)

add_library(ocr_flags INTERFACE)
target_compile_options(ocr_flags INTERFACE -Wall -Wextra -Werror)
if(OCR_SANITIZE)
  target_compile_options(ocr_flags INTERFACE -fsanitize=address)
  target_link_options(ocr_flags INTERFACE -fsanitize=address)
endif()

find_package(SDL2 REQUIRED)
find_package(SDL2_image REQUIRED)

add_subdirectory(src)
add_subdirectory(apps)
if(OCR_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()