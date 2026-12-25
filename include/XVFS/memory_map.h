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

enum FileAccessLevel
{
	FA_Invalid = 0,
	FA_Read = 1,
	FA_Write = 2,
	FA_Exec = 4,
	FA_All = FA_Read | FA_Write | FA_Exec
};

enum FileViewPermissionFlags
{
	FVP_Invalid = 0,
	FVP_Read = 1,
	FVP_Write = 2,
	FVP_Exec = 4,
};

#ifdef __cplusplus
extern "C" {
#endif

	
/**
 * Maps the file to virtual memory page using platform specific sys-calls.
 * @remarks For WIN32 the file_ref and page_ref pointers are getting mapped.
 * @param path File path to target file.
 * @param outHandle Resulting FileHandle struct reference to store result into.
 * @param accessFlags Access level of file defined by platform-agnostic FileAccessLevel enum.
 * @return True if file handle was created successfully; Otherwise false.
 */
bool map_file(char const * const path, FileHandle* outHandle, enum FileAccessLevel accessFlags);
	
bool map_file_readonly(char const * const path, FileHandle* outHandle);

/**
 * Queries the file size that the file_handle references, and store the result
 * in the fileHandle param's "total_size" field.
 * @param fileHandle The file handle to store the queried file size result.
 * @return True only-if successfully queried the file size.
 */
bool query_file_size(FileHandle * const fileHandle);

/**
 * Unmaps the references file from virtual pages.
 * @param fileHandle FileHandle to unmap the file references from.
 * @return True if successfully unmapped file references.
 */
bool unmap_file(FileHandle * const fileHandle);

bool map_view(FileHandle* const fileHandle, MappedView* outView,
	enum MappingPermissionsFlags mapPerm,
	unsigned long offsetHighBit,
	unsigned long offsetLowBit,
	unsigned long long byteCount);
bool unmap_view(MappedView* const viewHandle);

#ifdef PLATFORM_WINDOWS
	bool get_file_handle_win32(char const * const path,
		FileHandle* outHandle,
		enum FilePermission filePerm,
		enum FileShareModeFlags share_mode,
		enum FileOp fileOp,
		enum FileAttributeFlags fileAttribs);

	bool map_file_win32(FileHandle * const fileHandle,
		const char* sharedName,
		enum PagePermissionFlags pagePerm,
		unsigned long maxSizeHighBit,
		unsigned long maxSizeLowBit );

	bool map_view(FileHandle* const fileHandle, MappedView* outView,
		enum MappingPermissionsFlags mapPerm,
		unsigned long offsetHighBit,
		unsigned long offsetLowBit,
		unsigned long long byteCount);
#endif
	
#ifdef __cplusplus
}
#endif

#endif //! MEMORY_MAP_H