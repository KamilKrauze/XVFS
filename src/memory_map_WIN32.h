#ifndef MEMORY_MAP_WIN32_H
#define MEMORY_MAP_WIN32_H

#include "XVFS/memory_map.h"
#include "win32_file_api.h"

#ifdef __cplusplus
    #include <cstdio>
#else
    #include <stdio.h>
#endif

inline bool get_file_handle(
    char const* const path,
    FileHandle* p_out_handle,
    FilePermission filePerm,
    FileShareModeFlags share_mode_flags,
    FileOp file_op,
    FileAttributeFlags file_attribs)
{
    p_out_handle->file_ref = CreateFileA(path,
        filePerm,
        share_mode_flags,
        NULL,
        file_op,
        file_attribs,
        NULL);

    return (p_out_handle->file_ref != INVALID_HANDLE_VALUE);
}

inline bool get_file_handle_readonly(char const * const path, FileHandle* p_out_handle)
{
    return get_file_handle(path, p_out_handle,
        FPERM_Read,
        FS_Read,
        FOP_OpenExisting,
        FATTRIB_NORMAL);
}

inline bool __close_file_handle(FileHandle* p_file_handle)
{
    if (p_file_handle == NULL ||
        p_file_handle->file_ref == NULL ||
        p_file_handle->file_ref == INVALID_HANDLE_VALUE)
    {
        return false;
    }

    const bool success = CloseHandle(p_file_handle->file_ref);
    if (success)
    {
        p_file_handle->file_ref = NULL;
        p_file_handle->total_bytes = 0;
    }
    else {
        fprintf(stderr, "__close_file_handle(): Was unable to close file handle reference at %p.\n", p_file_handle->file_ref);
    }
    return success;
}

inline bool __map_file_vpage(FileHandle * const p_file_handle,
    const char* vpage_shared_name,
    PagePermissionFlags page_perms,
    unsigned long max_size_high_bits,
    unsigned long max_size_low_bits)
{
    if (p_file_handle == NULL ||
        p_file_handle->file_ref == NULL ||
        p_file_handle->file_ref == INVALID_HANDLE_VALUE)
    {
        fprintf(stderr, "__map_file_vpage(): FileHandle reference or internal file_ref reference is invalid.\n");
        return false;
    }

    if (p_file_handle->page_ref == NULL)
    {
        p_file_handle->page_ref = CreateFileMappingA(
            p_file_handle->file_ref,
            NULL,
            page_perms,
            max_size_high_bits,
            max_size_low_bits,
            vpage_shared_name
        );
    }

    if (p_file_handle->page_ref == NULL)
    {
        fprintf(stderr, "__map_file_vpage(): Unable to create virtual page of file.\n");
        return false;
    }

    return true;
}

inline bool __unmap_file_vpage(FileHandle* const p_file_handle)
{
    if (p_file_handle == NULL || p_file_handle->page_ref == NULL)
    {
        return false;
    }

    const bool success = CloseHandle(p_file_handle->page_ref);
    if (success)
    {
        p_file_handle->page_ref = NULL;
    }

    return success;
}

inline bool __map_view(
    FileHandle * const p_file_handle,
    MappedView * const p_out_view,
    MappingPermissionsFlags map_perms,
    unsigned long offset_high_bits,
    unsigned long offset_low_bits,
    unsigned long long bytes)
{
    if (p_out_view == NULL || p_file_handle == NULL || p_file_handle->page_ref == NULL)
    {
        return false;
    }

    p_out_view->data = MapViewOfFile(
            p_file_handle->page_ref,
            map_perms,
            offset_high_bits,
            offset_low_bits,
            (SIZE_T)bytes
        );

    if (p_out_view->data == NULL)
    {
        p_out_view->size = 0;
        return false;
    }

    p_out_view->size = (bytes == 0)
        ? p_file_handle->total_bytes
        : bytes;

    return true;
}

static inline bool falflags2fperm(
    FileAccessLevelFlags file_access_levels,
    FilePermission* file_perms)
{
    if (file_perms == NULL)
        return false;

    *file_perms = (FilePermission)0;

    if (file_access_levels & FA_Read)
        *file_perms |= FPERM_Read;

    if (file_access_levels & FA_Write)
        *file_perms |= FPERM_Write;

    if (file_access_levels & FA_Exec)
        *file_perms |= FPERM_Exec;

    if (file_access_levels & FA_All)
        *file_perms = FPERM_All;

    return true;
}


inline bool fvpflags2pageperm_win32(
    const FileViewPermissionFlags fvpf,
    PagePermissionFlags* pperm_flags)
{
    if (pperm_flags == NULL)
    {
        return false;
    }

    bool result = true;
    switch (fvpf)
    {
        case (FVP_Exec_ReadWrite):
            *pperm_flags = PPERM_Execute_ReadWrite;
            break;
        case (FVP_Exec_ReadOnly):
            *pperm_flags = PPERM_Execute_Read;
            break;
        case (FVP_ReadWrite):
            *pperm_flags = PPERM_ReadWrite;
            break;
        case (FVP_Read):
            *pperm_flags = PPERM_ReadOnly;
            break;
        default:
            *pperm_flags = -1;
            result = false;
            break;
    }

    return result;
}

inline bool fvpflags2mappermflags(
    const FileViewPermissionFlags fvpf,
    MappingPermissionsFlags* map_perm_flags
)
{
    if (map_perm_flags == NULL)
    {
        return false;
    }

    bool result = true;
    switch(fvpf)
    {
        case FVP_Exec_ReadWrite:
        case FVP_All:
            *map_perm_flags = MPERM_AllAccess;
            break;
        case FVP_ReadWrite:
            *map_perm_flags = MPERM_Read | MPERM_Write;
            break;
        case FVP_Write:
            *map_perm_flags = MPERM_Write;
            break;
        case FVP_Exec_ReadOnly:
        case FVP_Read:
            *map_perm_flags = MPERM_Read;
            break;
        default:
            *map_perm_flags = -1;
            result = false;
            break;
    }

    return result;
}

#endif
