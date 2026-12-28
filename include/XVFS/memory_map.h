#ifndef MEMORY_MAP_H
#define MEMORY_MAP_H

#include <stdbool.h>
#include "XVFS/platform.h"

#pragma region PLATFORM SPECIFICS
#if defined(PLATFORM_WINDOWS)

#include <windows.h>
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
	unsigned long long total_bytes;
} FileHandle;

/**
 * Data struct for storing a pointer reference to mapped view
 * and indicating byte size of view.
 */
typedef struct mappedView
{
	void* data;
	unsigned long long size;
} MappedView;

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Bit-flags determining the access permissions of a file handle.
 */
typedef enum filePermissionFlags
{
	FA_Invalid = 0,
	FA_Read = 1,
	FA_Write = 2,
	FA_Exec = 4,
	FA_All = FA_Read | FA_Write | FA_Exec
} FilePermissionFlags;

/**
 * Bit flags determining
 * permissions to the file view.
 */
typedef enum fileViewPermissionFlags
{
	FVP_Invalid = 0,
	FVP_Read = 1,
	FVP_Write = 2,
	FVP_ReadWrite = FVP_Write | FVP_Read,
	FVP_Exec = 8,
	FVP_Exec_ReadOnly = FVP_Exec | FVP_Read,
	FVP_Exec_ReadWrite = FVP_Exec | FVP_Write | FVP_Read,
	FVP_All = 64,
} FileViewPermissionFlags;

/**
 * Determines whether the file view is private or shared.
 */
typedef enum viewAccessPermissions
{
    VAP_Private = 1,
    VAP_Shared = 2,
    VAP_Shared_Validated = 3,
} ViewAccessPermissions;


/**
 * A simple cross platform function to initialise FileHandle data.
 * @param file_handle Reference to FileHandle struct to be initialise.
 */
void init_file_handle(FileHandle * const p_file_handle);

/**
 * Maps the file to virtual memory page using platform specific sys-calls.
 * @remarks For WIN32 the file_ref and page_ref pointers are getting mapped.
 * @param path File path to target file.
 * @param outHandle Resulting FileHandle struct reference to store result into.
 * @param accessFlags Access level of file defined by platform-agnostic FileAccessLevel enum.
 * @return True if file handle was created successfully; Otherwise false.
 */
bool map_file(char const * const path, FileHandle* p_out_handle, FilePermissionFlags access_flags);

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

#ifdef __cplusplus
}
#endif

#endif //! MEMORY_MAP_H
