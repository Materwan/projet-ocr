add_library(ocr_solver STATIC
  search_word.c solver.c)
target_include_directories(ocr_solver PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(ocr_solver
  PUBLIC  ocr_common
  PRIVATE SDL2::SDL2 SDL2_image::SDL2_image m)