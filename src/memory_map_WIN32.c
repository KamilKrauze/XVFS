#include "XVFS/memory_map.h"

#if defined(PLATFORM_WINDOWS)

#include "memory_map_WIN32_file_enums.h"


inline enum FilePermission convert_to_file_perm(enum FileAccessLevel fileAccessLevel);
inline enum FileShareModeFlags convert_to_share_flags(enum FileAccessLevel access_flags);
inline enum PagePermissionFlags convert_to_page_perms(enum FileAccessLevel access_flags);

bool get_file_handle_win32(char const* const path,
                           FileHandle* outHandle,
                           enum FilePermission filePerm,
                           enum FileShareModeFlags share_mode,
                           enum FileOp fileOp,
                           enum FileAttributeFlags fileAttribs)
{
    if (path == NULL || outHandle == NULL)
    {
        return false;
    }

    outHandle->file_ref = CreateFileA(path,
        filePerm,
        share_mode,
        NULL,
        fileOp,
        fileAttribs,
        NULL);

    if (outHandle->file_ref == INVALID_HANDLE_VALUE)
    {
        return false;
    }

    return true;
}

bool map_file_readonly(char const * const path, FileHandle* outHandle)
{
    return get_file_handle_win32(path, outHandle,
        FPERM_Read,
        FS_Read,
        FOP_OpenExisting,
        FATTRIB_NORMAL);
}

bool query_file_size(FileHandle * const fileHandle)
{
    if (fileHandle == NULL || fileHandle->file_ref == NULL || fileHandle->file_ref == INVALID_HANDLE_VALUE)
    {
        return false;
    }
    
    LARGE_INTEGER size;
    if (!GetFileSizeEx(fileHandle->file_ref, &size))
    {
        fileHandle->total_bytes = 0;
        return false;
    }

    fileHandle->total_bytes = (size_t)size.QuadPart;
    return true;
}

bool close_file_handle(FileHandle* fileHandle)
{
    if (fileHandle == NULL ||
            fileHandle->file_ref == NULL ||
            fileHandle->file_ref == INVALID_HANDLE_VALUE)
    {
        return false;
    }

    
    const bool success = CloseHandle(fileHandle->file_ref);
    if (success)
    {
        fileHandle->file_ref = NULL;
        fileHandle->total_bytes = 0;
    }
    return success;
}


bool map_file_win32(FileHandle * const fileHandle,
    const char* sharedName,
    enum PagePermissionFlags pagePerm,
    unsigned long maxSizeHighBit,
    unsigned long maxSizeLowBit)
{
    if (fileHandle == NULL ||
        fileHandle->file_ref == NULL ||
        fileHandle->file_ref == INVALID_HANDLE_VALUE)
    {
        return false;
    }
    
    fileHandle->page_ref = CreateFileMappingA(
        fileHandle->file_ref,
        NULL,
        pagePerm,
        maxSizeHighBit,
        maxSizeLowBit,
        sharedName);

    if (fileHandle->page_ref == NULL)
    {
        return false;
    }

    return true;
}

bool map_file(const char * const filepath, FileHandle * const outHandle, enum FileAccessLevel accessFlags)
{
    if (filepath == NULL || outHandle == NULL || accessFlags == FA_Invalid)
    {
        return false;
    }

    const enum FilePermission perms = convert_to_file_perm(accessFlags);
    const enum FileShareModeFlags share_mode = convert_to_share_flags(accessFlags);
    const enum PagePermissionFlags pperm_flags = convert_to_page_perms(accessFlags);
    
    const bool file_handle_result = get_file_handle_win32(filepath, outHandle,
        perms, share_mode, FileOp::FOP_OpenExisting, FileAttributeFlags::FATTRIB_NORMAL);
    const bool map_file_result = map_file_win32(outHandle, NULL, pperm_flags, 0, 0);
    
    return file_handle_result && map_file_result;
}

bool close_file_mapping(FileHandle* const fileHandle)
{
    if (fileHandle == NULL ||
            fileHandle->page_ref == NULL)
    {
        return false;
    }
    
    const bool success = CloseHandle(fileHandle->page_ref);
    if (success)
    {
        fileHandle->page_ref = NULL;
    }
    
    return success;
}

bool map_view(FileHandle* const fileHandle, MappedView* outView,
    enum MappingPermissionsFlags mapPerm,
    unsigned long offsetHighBit,
    unsigned long offsetLowBit,
    unsigned long long byteCount)
{
    if (outView == NULL || fileHandle == NULL || fileHandle->page_ref == NULL)
    {
        return false;
    }
    
    outView->data = MapViewOfFile(
            fileHandle->page_ref,
            mapPerm,
            offsetHighBit,
            offsetLowBit,
            (SIZE_T)byteCount
        );

    if (outView->data == NULL)
    {
        outView->size = 0;
        return false;
    }
    
    outView->size = (byteCount == 0)
        ? fileHandle->total_bytes
        : byteCount;
    
    return true;
}

bool unmap_view(MappedView* const viewHandle)
{
    const bool success = UnmapViewOfFile(viewHandle->data);
    viewHandle->data = NULL;
    viewHandle->size = 0;
    
    return success;
}

enum FilePermission convert_to_file_perm(enum FileAccessLevel fileAccessLevel)
{
    enum FilePermission result =
        (fileAccessLevel == FA_All) ? FPERM_All : FPERM_Read;
    
    int bitmask = 1;
    while (fileAccessLevel != FA_All && bitmask != FA_All)
    {
        const int flag = fileAccessLevel & bitmask;
        switch (flag)
        {
        case FA_Read:
            result |= FPERM_Read;
            break;
        case FA_Write:
            result |= FPERM_Write;
            break;
        case FA_Exec:
            result |= FPERM_Exec;
            break;
        default:
            bitmask <<= 1;
            continue;
        }

        bitmask <<= 1;
    }

    return result;
}

enum FileShareModeFlags convert_to_share_flags(enum FileAccessLevel access_flags)
{
    enum FileShareModeFlags result =
        (access_flags == FA_All) ? (FS_Write | FS_Read | FS_Delete) : 0;
    
    int bitmask = 1;
    while (access_flags != FA_All && bitmask != FA_All)
    {
        const int flag = access_flags & bitmask;
        switch (flag)
        {
        case FA_Read:
            result |= FS_Read;
            break;
        case FA_Write:
            result |= FS_Delete;
            break;
        default:
            bitmask <<= 1;
            continue;
        }

        bitmask <<= 1;
    }

    return result;
}

enum PagePermissionFlags convert_to_page_perms(enum FileAccessLevel access_flags)
{
    enum PagePermissionFlags result = PagePermissionFlags::PPERM_Invalid;
    
    if (access_flags & FA_Read)
    {
        result |= PPERM_ReadOnly;
    }
    if (access_flags & FA_Write)
    {
        if (result & PPERM_ReadWrite)
        {
            result = PPERM_ReadWrite;
        }
        else
        {
            result |= PPERM_WriteCopy;
        }
    }
    if (access_flags & FA_Exec)
    {
        if (result & PPERM_ReadWrite)
        {
            result = PPERM_Execute_ReadWrite;
        }
        else if (result & PPERM_ReadOnly)
        {
            result = PPERM_Execute_Read;
        }
        else if (result & PPERM_WriteCopy)
        {
            result = PPERM_Execute_WriteCopy;
        }
        else
        {
            result = PPERM_Execute;
        }
    }
    
    return result;
}

#endif