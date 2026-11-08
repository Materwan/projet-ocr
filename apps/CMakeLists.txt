add_executable(solver     solver.c)     # exécutables comme avant
target_link_libraries(solver PRIVATE ocr_solver)

add_executable(processing processing.c)
target_link_libraries(processing PRIVATE ocr_processing)

add_executable(ai         ai.c)
target_link_libraries(ai PRIVATE ocr_ai)

add_executable(interface  interface.c)
target_link_libraries(interface PRIVATE ocr_interface)

add_executable(ocr        main.c)            # programme final
target_link_libraries(ocr PRIVATE ocr_processing ocr_ai ocr_solver ocr_interface)