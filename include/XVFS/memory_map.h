#ifndef MEMORY_MAP_H
#define MEMORY_MAP_H

#include <stdbool.h>
#include "XVFS/platform.h"

#pragma region PLATFORM SPECIFICS
#if defined(PLATFORM_WINDOWS)

#include <windows.h>
#include "XVFS/file_api.h"

#elif defined(PLATFORM_UNIX)

#include <stddef.h>
#include <bits/types.h>

#endif //! PLATFORM_xxx
#pragma endregion PLATFORM SPECIFICS

/**
 * @brief 'file_ref' changes between Win32 (void*) and Unix (64-bit int) while
 * still maintaining the same byte size for consistency.
 * @remarks 'page_ref' is only used by Win32 API but remains defined to
 * maintain total byte-size consistency between platforms.
 */
typedef struct fileHandle
{
#if defined(PLATFORM_WINDOWS)
	void* file_ref;
#elif defined(PLATFORM_UNIX)
	__int64_t file_ref;
#else
#error "Current platform is not supported"
#endif
	void* page_ref;
	size_t total_bytes;
} FileHandle;

/**
 * Data struct for storing a pointer reference to mapped view
 * and indicating byte size of view.
 */
typedef struct mappedView
{
	void* data;
	size_t size;
} MappedView;

#ifdef __cplusplus
extern "C" {
#endif

typedef enum fileAccessLevelFlags
{
	FA_Invalid = 0,
	FA_Read = 1,
	FA_Write = 2,
	FA_Exec = 4,
	FA_All = FA_Read | FA_Write | FA_Exec
} FileAccessLevelFlags;

typedef enum fileViewPermissionFlags
{
	FVP_Invalid = 0,
	FVP_Read = 1,
	FVP_Write = 2,
	FVP_Exec = 4,
} FileViewPermissionFlags;

typedef enum viewAccessPermissions
{
    VAP_Private = 1,
    VAP_Shared = 2,
    VAP_Shared_Validated = 3,
} ViewAccessPermissions;

/**
 * Maps the file to virtual memory page using platform specific sys-calls.
 * @remarks For WIN32 the file_ref and page_ref pointers are getting mapped.
 * @param path File path to target file.
 * @param outHandle Resulting FileHandle struct reference to store result into.
 * @param accessFlags Access level of file defined by platform-agnostic FileAccessLevel enum.
 * @return True if file handle was created successfully; Otherwise false.
 */
bool map_file(char const * const path, FileHandle* p_out_handle, FileAccessLevelFlags access_flags);

bool map_file_readonly(char const * const path, FileHandle* p_out_handle);

/**
 * Queries the file size that the file_handle references, and store the result
 * in the fileHandle param's "total_size" field.
 * @param fileHandle The file handle to store the queried file size result.
 * @return True only-if successfully queried the file size.
 */
bool query_file_size(FileHandle * const p_in_file_handle);

/**
 * Unmaps the references file from virtual pages.
 * @param fileHandle FileHandle to unmap the file references from.
 * @return True if successfully unmapped file references.
 */
bool unmap_file(FileHandle * const p_file_handle);

/**
 * Maps the view to the file specified by the file handle.
 * @param p_in_file_handle File handle reference to map view from.
 * @param p_out_view_handle Mapped file view reference. (Valid if mapped successfully).
 * @param permission_flags Sets what kind of operations can be done in the mapped view.
 * @param view_access_flags Whether mapped view is private or shared memory.
 * @param bytes Total bytes to allocate to view mapping.
 * @param offset_bytes Starting byte offset to read bytes from in file.
 * @return True only-if successfully mapped view.
 */
bool map_view(
    FileHandle* const p_in_file_handle,
    MappedView* const p_out_view_handle,
    FileViewPermissionFlags permission_flags,
    ViewAccessPermissions view_access_flags,
    unsigned long long bytes,
    unsigned long long offset_bytes);

/**
 * Unmaps the view specified in the view handle.
 * @return True if successfully un-mapped view.
 */
bool unmap_view(MappedView * const p_view_handle);

#ifdef PLATFORM_WINDOWS
bool get_file_handle_win32(char const * const path,
	FileHandle* outHandle,
	enum FilePermission filePerm,
	enum FileShareModeFlags share_mode,
	enum FileOp fileOp,
	enum FileAttributeFlags fileAttribs);
bool get_file_handle_readonly(char const * const path, FileHandle* outHandle);
bool close_file_handle(FileHandle* fileHandle);

bool map_file_win32(FileHandle * const fileHandle,
	const char* sharedName,
	enum PagePermissionFlags pagePerm,
	unsigned long maxSizeHighBit,
	unsigned long maxSizeLowBit );

bool map_view_win32(FileHandle* const fileHandle, MappedView* outView,
	enum MappingPermissionsFlags mapPerm,
	unsigned long offsetHighBit,
	unsigned long offsetLowBit,
	unsigned long long byteCount);
#endif

#ifdef __cplusplus
}
#endif

#endif //! MEMORY_MAP_H
