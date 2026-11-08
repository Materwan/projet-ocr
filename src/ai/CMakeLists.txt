add_library(ocr_ai STATIC
  loss.c ml.c ai.c)
target_include_directories(ocr_ai PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(ocr_ai
  PUBLIC  ocr_common
  PRIVATE SDL2::SDL2 SDL2_image::SDL2_image m)