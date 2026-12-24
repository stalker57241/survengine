enable_language(CXX)


include(FetchContent)
FetchContent_Declare(
    VulkanMemoryAllocator
    GIT_REPOSITORY https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator
    GIT_TAG        v3.5.0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(VulkanMemoryAllocator)

add_library(vma STATIC vma.cpp)
target_link_libraries(vma PUBLIC GPUOpen::VulkanMemoryAllocator)
target_link_libraries(vma PRIVATE surv_headers)
