#ifndef PLATFORM_H
#define PLATFORM_H

#if defined(WIN32) || defined(_WIN32) || (defined(__WIN32) && !defined(__CYGWIN__)) || defined(_WIN64)

/**
 * Internal macro to indicate that this project is using the Win32 header for memory mapping.
 */
#define PLATFORM_WINDOWS 1
#define WINDOWS_LEAN_AND_MEAN 1 // Making sure to strip out other unrelated Win32 features from this library like winsock.

#elif defined(__unix__)

/**
 * Internal macro to indicate that this project is using the 'sys/mman.h' Unix headers for memory mapping
 */
#define PLATFORM_UNIX 1

#else

#error "Current platform is not supported in this project"

#endif

#endif // ! PLATFORM_H
