set(OCR_TESTS
  "test_array:ocr_common"      "test_matrix:ocr_common"
  "test_random:ocr_common"     "test_image:ocr_processing"
  "test_crop:ocr_processing"   "test_get_grid:ocr_processing"
  "test_ml:ocr_ai"             "test_search_word:ocr_solver")

foreach(entry IN LISTS OCR_TESTS)
  string(REPLACE ":" ";" parts "${entry}")
  list(GET parts 0 name)
  list(GET parts 1 lib)
  add_executable(${name} ${name}.c)
  target_link_libraries(${name} PRIVATE ${lib})
  add_test(NAME ${name} COMMAND ${name})
endforeach()