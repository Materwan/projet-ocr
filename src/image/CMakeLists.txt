add_library(ocr_image STATIC image.c)
target_include_directories(ocr_image PUBLIC
    ${PROJECT_SOURCE_DIR}/src
    ${PROJECT_SOURCE_DIR}/src/image)
# image.h includes the SDL headers, so SDL is part of the public interface.
target_link_libraries(ocr_image
    PUBLIC  ocr_common SDL2::SDL2 SDL2_image::SDL2_image
    PRIVATE m)
