/**
 * @file errno.h
 * @brief Declares the C89 error indicator and required error constants.
 */

#ifndef WCRT_ERRNO_H
#define WCRT_ERRNO_H

#if defined(WCRT_GNU_CPP) && defined(__cplusplus) && \
    __cplusplus >= 201103L && !defined(WCRT_C89)
#define WCRT_GNU_CPP_ERRNO_ACTIVE 1
#endif

/** @brief Domain error reported by a mathematical function. */
#define EDOM 33

/** @brief Range error reported by a mathematical or conversion function. */
#define ERANGE 34

/** @brief Invalid argument reported by Microsoft compatibility interfaces. */
#define EINVAL 22

/** @brief Illegal byte sequence reported by character conversion. */
#define EILSEQ 42

/** @brief Insufficient storage reported by an allocating implementation. */
#define ENOMEM 12

/** @brief Permission denied by a filesystem operation. */
#define EACCES 13

/** @brief File or path component was not found. */
#define ENOENT 2

/** @brief A filesystem object already exists. */
#define EEXIST 17

/** @brief A file descriptor is invalid or not open. */
#define EBADF 9

/** @brief A resource is busy. */
#define EBUSY 16

/** @brief Blocking Microsoft range-lock attempts were exhausted. */
#define EDEADLOCK 36

/** @brief A path component is not a directory. */
#define ENOTDIR 20

/** @brief An operation requiring a non-directory received a directory. */
#define EISDIR 21

/** @brief Process file-table capacity was exhausted. */
#define EMFILE 24

/** @brief A device has no space available. */
#define ENOSPC 28

/** @brief A seek was requested on a pipe. */
#define ESPIPE 29

/** @brief A write was requested on a pipe without a reader. */
#define EPIPE 32

/** @brief A directory cannot be removed because it is not empty. */
#define ENOTEMPTY 41

#if defined(WCRT_POSIX) || defined(WCRT_MS_ERRNO) ||                           \
    defined(WCRT_GNU_CPP_ERRNO_ACTIVE)
/** @brief A low-level input/output error occurred. */
#define EIO 5

/** @brief The file or requested file size was too large. */
#define EFBIG 27
#endif

#if defined(WCRT_POSIX) || defined(WCRT_GNU_CPP_ERRNO_ACTIVE)
/** @brief Operation was not permitted. */
#define EPERM 1

/** @brief An operation was interrupted. */
#define EINTR 4

/** @brief The requested device or address was unavailable. */
#define ENXIO 6

/** @brief The operation should be attempted again. */
#define EAGAIN 11

/** @brief The requested operation is not implemented. */
#define ENOSYS 40
#endif

#if defined(WCRT_GNU_CPP_ERRNO_ACTIVE)
/* Error-code values expected by the MinGW libstdc++ headers and binaries. */
#define ESRCH 3
#define E2BIG 7
#define ENOEXEC 8
#define ECHILD 10
#define EFAULT 14
#define EXDEV 18
#define ENODEV 19
#define ENFILE 23
#define ENOTTY 25
#define EROFS 30
#define EMLINK 31
#define EDEADLK EDEADLOCK
#define ENAMETOOLONG 38
#define ENOLCK 39
#define EADDRINUSE 100
#define EADDRNOTAVAIL 101
#define EAFNOSUPPORT 102
#define EALREADY 103
#define EBADMSG 104
#define ECANCELED 105
#define ECONNABORTED 106
#define ECONNREFUSED 107
#define ECONNRESET 108
#define EDESTADDRREQ 109
#define EHOSTUNREACH 110
#define EIDRM 111
#define EINPROGRESS 112
#define EISCONN 113
#define ELOOP 114
#define EMSGSIZE 115
#define ENETDOWN 116
#define ENETRESET 117
#define ENETUNREACH 118
#define ENOBUFS 119
#define ENODATA 120
#define ENOLINK 121
#define ENOMSG 122
#define ENOPROTOOPT 123
#define ENOSR 124
#define ENOSTR 125
#define ENOTCONN 126
#define ENOTRECOVERABLE 127
#define ENOTSOCK 128
#define ENOTSUP 129
#define EOPNOTSUPP 130
#define EOVERFLOW 132
#define EOWNERDEAD 133
#define EPROTO 134
#define EPROTONOSUPPORT 135
#define EPROTOTYPE 136
#define ETIME 137
#define ETIMEDOUT 138
#define ETXTBSY 139
#define EWOULDBLOCK 140
#undef WCRT_GNU_CPP_ERRNO_ACTIVE
#endif

/** @brief Microsoft secure-CRT error-code type. */
typedef int errno_t;

/** @brief Process-global C89 error indicator storage. */
#if defined(WCRT_DLL)
__declspec(dllimport) extern int wcrt_errno;
#else
extern int wcrt_errno;
#endif

/** @brief Modifiable lvalue containing the current error indicator. */
#define errno wcrt_errno

#if defined(WCRT_MS_ERRNO)
/** @brief Returns the address of WCRT's process-wide error indicator. */
#ifdef __cplusplus
extern "C" {
#endif
#if defined(WCRT_DLL)
__declspec(dllimport)
#endif
int *_errno(void);
#if defined(WCRT_DLL)
__declspec(dllimport)
#endif
errno_t _get_errno(int *value);
#if defined(WCRT_DLL)
__declspec(dllimport)
#endif
errno_t _set_errno(int value);
#ifdef __cplusplus
}
#endif
#endif

#endif
