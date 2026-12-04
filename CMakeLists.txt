add_library(allocator STATIC
        allocator.c
        allocator.h
        alloc_size.h
        pbuffer.c
        pbuffer.h
)


target_include_directories(allocator PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

