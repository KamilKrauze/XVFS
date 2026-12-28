#include "XVFS/memory_map.h"

#if defined(PLATFORM_WINDOWS)

#include "memory_map_WIN32.h"

    void init_file_handle(FileHandle * const p_file_handle)
    {
        if (p_file_handle == NULL)
        {
            fprintf_s(stderr, "init_file_handle(): file_handle refernce is invalid or innaccessible.\n\tp_out_handle: %p", p_file_handle);
            return;
        }

        p_file_handle->file_ref = NULL;
        p_file_handle->page_ref = NULL;
        p_file_handle->total_bytes = 0;
    }


    bool map_file(char const *const path, FileHandle *p_out_handle, FilePermissionFlags access_flags) {
    if (path == NULL || p_out_handle == NULL)
    {
        fprintf_s(stderr, "map_file(): References passed-in are invalid or innaccessible.\n\tpath: %p\n\tp_out_handle: %p", path, p_out_handle);
        return false;
    }

    if (access_flags == FA_Invalid)
    {
        fprintf_s(stderr, "map_file(): access_flags value is invalid %d", access_flags);
        return false;
    }

    FilePermission file_perms;
    const bool fperm_conv_result = fpflags2fperm(access_flags, &file_perms);
    if (fperm_conv_result == false)
    {
        return false;
    }

    FileShareModeFlags share_mode_flags = 0;
    if (access_flags & FA_Read)
    {
        share_mode_flags |= FS_Read;
    }
    if (access_flags & FA_Read)
    {
        share_mode_flags |= FS_Write;
    }

    return get_file_handle(path, p_out_handle, fperm_conv_result, share_mode_flags, FOP_OpenExisting, FATTRIB_NORMAL);
}

bool map_file_readonly(char const * const path, FileHandle* p_out_handle)
{
    return get_file_handle_readonly(path, p_out_handle);
}


bool query_file_size(FileHandle * const p_in_file_handle)
{
    if (p_in_file_handle == NULL || p_in_file_handle->file_ref == NULL || p_in_file_handle->file_ref == INVALID_HANDLE_VALUE)
    {
        fprintf(stderr, "query_file_size(): FileHandle reference or internal file_ref reference is invalid.\n");
        return false;
    }

    LARGE_INTEGER size;
    if (!GetFileSizeEx(p_in_file_handle->file_ref, &size))
    {
        p_in_file_handle->total_bytes = 0;
        return false;
    }

    p_in_file_handle->total_bytes = (size_t)size.QuadPart;

    return true;
}

bool unmap_file(FileHandle * const p_file_handle)
{
    return  __unmap_file_vpage(p_file_handle) &&
            __close_file_handle(p_file_handle);
}

bool map_view(
    FileHandle * const p_in_file_handle,
    MappedView * const p_out_view_handle,
    FileViewPermissionFlags permission_flags,
    ViewAccessPermissions view_access_flags,
    unsigned long long bytes,
    unsigned long long offset_bytes)
{
    PagePermissionFlags pperm_flags;
    MappingPermissionsFlags mperm_flags;
    const bool pperm_convert_result = fvpflags2pageperm_win32(permission_flags, &pperm_flags);
    const bool mperm_convert_result = fvpflags2mappermflags(permission_flags, &mperm_flags);

    if (!pperm_convert_result || !mperm_convert_result)
    {
        fprintf(stderr, "map_view(): Failed to convert to WIN32 page or mapping permission flags!\n");
        return false;
    }

    SYSTEM_INFO sys_info = {};
    GetSystemInfo(&sys_info);

    const unsigned long long granularity = sys_info.dwAllocationGranularity;

    const unsigned long long aligned_offset = offset_bytes - (offset_bytes % granularity);

    const unsigned long long displacement = offset_bytes - aligned_offset;

    const unsigned long long mapping_size = bytes + displacement;

    const unsigned long offset_high = (unsigned long)(aligned_offset >> 32);

    const unsigned long offset_low = (unsigned long)(aligned_offset & 0xFFFFFFFFULL);

    const bool win32_page_mapping_result = __map_file_vpage(
        p_in_file_handle,
        NULL,
        pperm_flags,
        0,0
    );

    if (!win32_page_mapping_result)
    {
        fprintf(stderr, "map_view(): Failed to map file as virtual page.\n");
        return false;
    }

    const bool map_view_result = __map_view(
        p_in_file_handle,
        p_out_view_handle,
        mperm_flags,
        offset_high,
        offset_low,
        bytes);

    return map_view_result;
}

bool unmap_view(MappedView* const viewHandle)
{
    const bool success = UnmapViewOfFile(viewHandle->data);

    if (success)
    {
        viewHandle->data = NULL;
        viewHandle->size = 0;
    }

    return success;
}

#endif
