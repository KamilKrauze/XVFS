#include <XVFS/memory_map.h>
#include <stdio.h>
#include <string_view>
#include <iostream>

int main()
{
    const char* path = "hello.txt";
    FileHandle file_handle{
        .file_ref = nullptr,
        .page_ref = nullptr,
        .total_bytes = 0,
    };

    map_file(path, &file_handle, FileAccessLevelFlags::FA_Read);

    query_file_size(&file_handle);

    printf("Size: %llu\n", file_handle.total_bytes);

    MappedView view { .data = nullptr, .size = 0 };
    const bool is_map_view_success = map_view(&file_handle, &view, FileViewPermissionFlags::FVP_Read, ViewAccessPermissions::VAP_Private, 72, 0);
    if (!is_map_view_success)
    {
        fprintf_s(stderr, "Failed to map view with map_view.\n");
    }

    printf("View Size: %llu\n", view.size);

    char* bytes = (char*)view.data;
    fwrite(bytes, 1, view.size, stdout);

    std::string str (bytes, view.size);
    printf_s("str.size: %llu\n", str.size());
    printf_s("str.c_str(): %s\n", str.c_str());

    const bool closed_view = unmap_view(&view);
    if (!closed_view)
    {
        fprintf_s(stderr, "Failed to unmap view handle with unmap_view.\n");
    }

    unmap_file(&file_handle);

    return 0;
}
