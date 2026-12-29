#include <XVFS/memory_map.h>

#include <exception>
#include <string>
#include <iostream>
#include <type_traits>
#include <concepts>
#include <string>
#include <string_view>
#include <cstdio>

template <typename T>
concept NarrowStringLike =
    !std::same_as<std::remove_cvref_t<T>, std::nullptr_t> &&
    std::convertible_to<T, std::string_view>;

template <typename T>
concept WideStringLike =
    !std::same_as<std::remove_cvref_t<T>, std::nullptr_t> &&
    std::convertible_to<T, std::wstring_view>;

template <typename T>
concept StringLike = NarrowStringLike<T> || WideStringLike<T>;

template <StringLike StrT, typename... Args>
inline void print(const StrT& msg, const Args&... args)
{
    if constexpr (NarrowStringLike<StrT>)
    {
        const std::string message = std::vformat(std::string_view(msg), std::make_format_args(args...));
        std::printf("%s", message.c_str());
    }
    else
    {
        const std::wstring message = std::vformat(std::wstring_view(msg), std::make_wformat_args(args...));
        std::wcout << message << L'\n';
    }
}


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
        print("assert_equal() failed \n\tExpected: {0}\n\tActual: {1}\n", expected, actual);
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

    print("Size: {}\n", file_handle.total_bytes);
    assert_equal(file_handle.total_bytes, 1766);


    MappedView view { .data = nullptr, .size = 0 };
    const bool is_map_view_success = map_view(&file_handle, &view, FileViewPermissionFlags::FVP_Read, ViewAccessPermissions::VAP_Private, 72, 0);
    if (!is_map_view_success)
    {
        print("Failed to map view with map_view.\n");
    }

    print("View Size: {}\n", view.size);

    char* bytes = (char*)view.data;
    fwrite(bytes, 1, view.size, stdout);
    assert_equal(view.size, 72);

    std::string str (bytes, view.size);


    print("str.size: {}\n", str.size());
    print("str.c_str(): {}\n", str.c_str());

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
        print("Failed to unmap view handle with unmap_view.\n");
    }

    unmap_file(&file_handle);

    return 0;
}
