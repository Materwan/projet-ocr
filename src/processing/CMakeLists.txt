add_library(ocr_processing STATIC
  get_grid.c crop.c convolution.c processing.c)
target_include_directories(ocr_processing PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(ocr_processing
  PUBLIC  ocr_common ocr_image
  PRIVATE m)
