#include "XVFS/memory_map.h"
#include <stdbool.h>

#if defined(PLATFORM_UNIX)

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/mman.h>
#include <stdint.h>
#include <stdio.h>

#if defined(__GNUG__)
#include <cstddef>
#endif

static void get_base_address(void* target_addr, size_t target_byte_count, void** base_addr_result, size_t* true_byte_count);

static bool translate_file_perms_level_to_native(
    FilePermissionFlags file_perms_flags,
    int* out_native_flags);

static bool file_view_perms_to_native_prot_flags(
    FileViewPermissionFlags permissions,
    int* out_native_protection);

static bool view_access_to_native_access(
    ViewAccessPermissions access_perms,
    int* out_native_access
);

void init_file_handle(FileHandle * const p_file_handle)
{
    if (p_file_handle == NULL)
    {
        fprintf(stderr, "init_file_handle(): file_handle refernce is invalid or innaccessible.\n\tp_out_handle: %p", p_file_handle);
        return;
    }

    p_file_handle->file_ref = (__int64_t)NULL;
    p_file_handle->page_ref = NULL;
    p_file_handle->total_bytes = 0;
}

bool map_file(const char *const path, FileHandle *p_out_handle, FilePermissionFlags access_flags)
{
    if (path == NULL || p_out_handle == NULL)
    {
        fprintf(stderr, "map_file(): References passed-in are invalid or innaccessible.\n\tpath: %p, p_out_handle: %p", path, p_out_handle);
        return false;
    }

    if (access_flags == FA_Invalid)
    {
        fprintf(stderr, "map_file(): access_flags value is invalid %d", access_flags);
        return false;
    }

    int out_native_flags = -1;
    const bool conv_result = translate_file_perms_level_to_native(access_flags, &out_native_flags);
    if (conv_result)
    {
        return false;
    }

    p_out_handle->file_ref = open(path, out_native_flags);
    if (p_out_handle->file_ref == -1)
    {
        perror("map_file(): Failed to create file handle");
        return false;
    }
    return true;
}

bool map_file_readonly(char const * const path, FileHandle* outHandle)
{
    if (path == NULL)
    {
        return false;
    }

    outHandle->file_ref = open(path, O_RDONLY);
    if (outHandle->file_ref == -1)
    {
        perror("map_file_readonly(): Failed to create file handle.");
        return false;
    }

    return true;
}

bool query_file_size(FileHandle * const p_file_handle)
{
    if (p_file_handle == NULL)
    {
        return false;
    }

    struct stat st;

    if (fstat(p_file_handle->file_ref, &st) == -1)
    {
        p_file_handle->total_bytes = 0;
        return false;
    }

    p_file_handle->total_bytes = st.st_size;
    return true;
}

bool unmap_file(FileHandle * const p_file_handle)
{
    if (p_file_handle == NULL)
    {
        return false;
    }

    const bool result = close(p_file_handle->file_ref) == 0;
    if (result)
    {
        p_file_handle->page_ref = NULL;
        p_file_handle->total_bytes = 0;
    }

    return result;
}

bool map_view(
    FileHandle* const p_in_file_handle,
    MappedView* const p_out_view_handle,
    FileViewPermissionFlags permission_flags,
    ViewAccessPermissions view_access_flags,
    unsigned long long bytes,
    unsigned long long offset_bytes)
{
    if (!p_in_file_handle || !p_out_view_handle || p_in_file_handle->file_ref < 0)
    {
        fprintf(stderr, "map_view(): Invalid reference(s) were provided.\n");
        return false;
    }

    if (bytes == 0 ||
        offset_bytes > p_in_file_handle->total_bytes ||
        bytes > p_in_file_handle->total_bytes - offset_bytes)
    {
        return false;
    }

    long pageSize = sysconf(_SC_PAGESIZE);

    if (pageSize <= 0)
    {
        fprintf(stderr, "map_view(): Failed to request system page size.\n");
        return false;
    }

    uint64_t aligned_offset = offset_bytes - (offset_bytes % (uint64_t)pageSize);

    size_t delta = (size_t)(offset_bytes - aligned_offset);

    if (bytes > SIZE_MAX - delta)
    {
        fprintf(stderr, "map_view(): Requested bytes is larger than architecture allows!\n");
        return false;
    }

    size_t mappedSize = (size_t)bytes + delta;

    int native_prot_flags = 0;
    const bool prot_flags_conv_result = file_view_perms_to_native_prot_flags(permission_flags, &native_prot_flags);

    int native_access_flags = 0;
    const bool access_flags_conv_result = view_access_to_native_access(view_access_flags, &native_access_flags);

    if (!prot_flags_conv_result)
    {
        fprintf(stderr, "map_view(): Failed to convert FileViewPerms to native protection flags");
        return false;
    }

    if (!access_flags_conv_result)
    {
        fprintf(stderr, "map_view(): Failed to convert ViewAccessPerms to access flags");
        return false;
    }

    void* address = mmap(
        NULL,
        mappedSize,
        native_prot_flags,
        native_access_flags,
        p_in_file_handle->file_ref,
        (off_t)aligned_offset
    );

    if (address == MAP_FAILED)
    {
        fprintf(stderr, "map_view(): mmap() invocation failed.\n");
        perror("map_view(): mmap() failed\n\t.");
        return false;
    }

    p_out_view_handle->data = (char*)address + delta;
    p_out_view_handle->size = (size_t)bytes;

    return true;
}

bool unmap_view(MappedView * const p_view_handle)
{
    if (p_view_handle == NULL || p_view_handle->data == NULL || p_view_handle->size <= 0)
    {
        fprintf(stderr, "unmap_view(): View handle reference or data of reference were invalid.\n");
        return false;
    }

    void* base_addr = NULL;
    size_t total_size = 0;
    get_base_address(p_view_handle->data, p_view_handle->size, &base_addr, &total_size);

    const int unmap_status_code = munmap(base_addr, total_size);
    const bool is_success = unmap_status_code == 0;
    if (is_success)
    {
        p_view_handle->data = NULL;
        p_view_handle->size = 0;
    }
    else {
        perror("unmap_view(): munmap() failed.\n");
    }

    return is_success;
}

/////////////////////////// STATICS //////////////////////////////////

static void get_base_address(
    void* target_addr, size_t target_byte_count,
    void** base_addr_result, size_t* true_byte_count)
{
    if (target_addr == NULL)
    {
        fprintf(stderr, "get_base_address(): target_addr reference is null.\n");
        return;
    }
    if (true_byte_count == NULL)
    {
        fprintf(stderr, "get_base_address(): true_byte_count reference is null.\n");
        return;
    }

    const uintptr_t PAGE_SIZE = (uintptr_t)sysconf(_SC_PAGESIZE);
    const uintptr_t ADDR = (uintptr_t)(target_addr);
    const uintptr_t OFFSET_IN_PAGE = ADDR % PAGE_SIZE;

    *base_addr_result = (void*)(ADDR - OFFSET_IN_PAGE);
    *true_byte_count = target_byte_count + OFFSET_IN_PAGE;
}


static bool translate_file_perms_level_to_native(
    FilePermissionFlags file_perms_flags,
    int* out_native_flags)
{
    if (out_native_flags == NULL)
    {
        return false;
    }

    switch (file_perms_flags)
    {
        case FA_Invalid:
            return false;
        case FA_All:
            *out_native_flags = O_RDWR;
            break;
        case (FA_Write | FA_Read):
            *out_native_flags = O_RDWR;
            break;
        case FA_Read:
            *out_native_flags = O_RDONLY;
            break;
        case FA_Exec:
            return false;
    }

    return true;
}


static bool file_view_perms_to_native_prot_flags(
    FileViewPermissionFlags permission_flags,
    int* out_native_protection)
{
    bool result = false;

    if (permission_flags & FVP_Read)
    {
        *out_native_protection |= PROT_READ;
        result = true;
    }

    if (permission_flags & FVP_Write)
    {
        *out_native_protection |= PROT_WRITE;
        result = true;
    }

    return result;
}

static bool view_access_to_native_access(
    ViewAccessPermissions access_perms,
    int* out_native_access
)
{
    switch (access_perms)
    {
        case VAP_Private:
            *out_native_access = MAP_PRIVATE;
            break;
        case VAP_Shared:
            *out_native_access = MAP_SHARED;
            break;
        case VAP_Shared_Validated:
            *out_native_access = MAP_SHARED_VALIDATE;
        default:
            return false;
    }

    return true;
}

#endif
