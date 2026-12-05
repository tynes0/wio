add_library(dtlog STATIC
    src/dtlog.cpp
    include/dtlog.h
)

target_include_directories(dtlog PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

set_target_properties(dtlog PROPERTIES FOLDER "libs")
