#include <XVFS/memory_map.h>
#include <stdio.h>

#ifdef PLATFORM_WINDOWS

int main()
{
    FileHandle file_handle = {
        .file_ref = nullptr,
        .page_ref = nullptr,
        .total_bytes = 0
    };

    const char* file_path = "hello.txt";

    bool is_mapped = false, is_mapped_closed = false;
    bool is_viewed = false, is_viewed_closed = false;

    is_mapped = map_file(file_path, &file_handle, FileAccessLevelFlags::FA_Read);

    query_file_size(&file_handle);
    printf("File size: %llu\n", file_handle.total_bytes);

    MappedView view {
        .data = nullptr,
        .size = 0,
    };
    is_viewed = map_view(
        &file_handle, &view,
        FileViewPermissionFlags::FVP_Read,
        ViewAccessPermissions::VAP_Private,
        57, 0);
    {
        char* bytes = (char*)view.data;
        fwrite(bytes, 1, view.size, stdout);
    }

    is_viewed_closed = unmap_view(&view);

    is_mapped_closed = unmap_file(&file_handle);
}

#endif

#ifdef PLATFORM_UNIX

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/mman.h>

#include <format>
#include <iostream>

int main()
{
    const char* path = "hello.txt";
    FileHandle file_handle{
        .file_ref = -1,
        .page_ref = nullptr,
        .total_bytes = 0,
    };

    map_file(path, &file_handle, FileAccessLevelFlags::FA_Read);

    query_file_size(&file_handle);

    std::cout << std::format("Size: {}", file_handle.total_bytes).c_str() << "\n";


    MappedView view { .data = NULL, .size = 0 };
    const bool is_map_view_success = map_view(&file_handle, &view, FileViewPermissionFlags::FVP_Read, ViewAccessPermissions::VAP_Private, 55, 11);
    if (!is_map_view_success)
    {
        std::cerr << "Failed to map view with map_view. \n";
    }

    char* bytes = (char*)view.data;
    fwrite(bytes, 1, view.size, stdout);

    std::cout << std::endl << std::format("View size: {}", view.size).c_str() << "\n";

    const bool closed_view = unmap_view(&view);
    if (!closed_view)
    {
        std::cerr << "Failed to unmap view handle with unmap_view. \n";
    }

    unmap_file(&file_handle);

    return 0;
}


#endif
