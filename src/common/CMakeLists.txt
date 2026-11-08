add_library(ocr_common STATIC array.c image.c matrix.c random.c)
target_include_directories(ocr_common PUBLIC
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}/src/common)
target_link_libraries(ocr_common
    PUBLIC ocr_flags
    PRIVATE m)