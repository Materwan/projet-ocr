add_library(ocr_interface STATIC
  interface.c)
target_include_directories(ocr_interface PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(ocr_interface
  PUBLIC  ocr_common
  PRIVATE SDL2::SDL2 SDL2_image::SDL2_image m)