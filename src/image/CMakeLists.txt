add_library(ocr_image STATIC image.c)
target_include_directories(ocr_image PUBLIC ${PROJECT_SOURCE_DIR}/src)
target_link_libraries(ocr_image
    PUBLIC  ocr_common SDL2::SDL2 SDL2_image::SDL2_image
    PRIVATE m)
