#include <XVFS/memory_map.h>
#include <cassert>
#include <exception>
#include <string>
#include <iostream>

template<typename T1, typename T2>
void assert_equal(T1 actual, T2 expected)
{
    try
    {
        bool is_true = actual == expected;
        if (!is_true)
        {
            throw std::exception();
        }
    }
    catch (std::exception e)
    {
        std::cout   << "assert_equal() failed \n"
                    << "Expected: \n" << expected << "\n"
                    << "Actual: \n" << actual << "\n";
    }
}

void assert_equal_str(const std::string & actual, const std::string & expected)
{
    assert_equal(actual, expected);
}

int main()
{
    const char* path = "hello.txt";
    FileHandle file_handle;
    init_file_handle(&file_handle);

    map_file_readonly(path, &file_handle);

    query_file_size(&file_handle);

    printf("Size: %llu\n", file_handle.total_bytes);
    assert_equal(file_handle.total_bytes, 1766);

    MappedView view { .data = nullptr, .size = 0 };
    const bool is_map_view_success = map_view(&file_handle, &view, FileViewPermissionFlags::FVP_Read, ViewAccessPermissions::VAP_Shared, 72, 0);
    if (!is_map_view_success)
    {
        fprintf(stderr, "Failed to map view with map_view.\n");
    }

    printf("View Size: %llu\n", view.size);


    char* bytes = (char*)view.data;
    fwrite(bytes, 1, view.size, stdout);
    assert_equal(view.size, 72);

    std::string str (bytes, view.size);
    printf("str.size: %lu\n", str.size());
    printf("str.c_str(): %s\n", str.c_str());

    const std::string expected_str =
        "Test lines1\n"
        "Test lines2\n"
        "Test lines3\n"
        "Test lines4\n"
        "Test lines5\n"
        "Test lines6\n";

    assert_equal(str.size(), expected_str.size());
    assert_equal_str(str, expected_str);

    const bool closed_view = unmap_view(&view);
    if (!closed_view)
    {
        fprintf(stderr, "Failed to unmap view handle with unmap_view.\n");
    }

    unmap_file(&file_handle);

    return 0;
}
