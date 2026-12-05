add_library(frenum INTERFACE)

target_include_directories(frenum INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

set_target_properties(frenum PROPERTIES FOLDER "libs")
