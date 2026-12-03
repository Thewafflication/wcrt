/**
 * @file stdio.c
 * @brief Implements C89 streams, files, and unformatted input and output.
 */

#define WCRT_POSIX 1

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <share.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <wcrt/gnu_crt.h>

#include "internal/file.h"
#include "internal/lock.h"

FILE __wcrt_stdin;
FILE __wcrt_stdout;
FILE __wcrt_stderr;

FILE *__cdecl __acrt_iob_func(unsigned int index)
{
    switch (index) {
        case 0: return stdin;
        case 1: return stdout;
        case 2: return stderr;
        default: return NULL;
    }
}

/** @brief Storage for dynamically opened streams. */
static FILE wcrt_streams[FOPEN_MAX];
/**
 * @brief Records which dynamic stream slots are claimed.
 *
 * Occupancy is tracked separately from the stream contents so that a slot is
 * claimed before it is opened and released only after it is closed. A
 * concurrent caller therefore never receives a slot that another thread is
 * still preparing or tearing down. The layout of FILE is unaffected.
 */
static unsigned char wcrt_stream_used[FOPEN_MAX];
/** @brief Serializes claims and releases of the dynamic stream table. */
static struct wcrt_lock wcrt_stream_lock;
enum { WCRT_NO_COMMIT, WCRT_COMMIT_READ, WCRT_COMMIT_WRITE };
#define WCRT_MS_IOCOMMIT 0x0800
static int wcrt_commode;
/* Commit mode is published only after opening the stream. fflush(NULL)
 * can then skip streams that have no work or may be blocked reading. */
static unsigned char wcrt_commit_streams[FOPEN_MAX + 3];
/* The locks outlive each use of a slot. Reopening a file resets its stream
 * state without replacing the critical section or changing the FILE layout. */
static struct wcrt_lock wcrt_file_locks[FOPEN_MAX + 3];
/** @brief Storage returned when tmpnam receives a null pointer. */
static char wcrt_temporary_name[L_tmpnam];

/** @brief Initializes a standard stream when first referenced. */
void __wcrt_prepare_stream(FILE *stream)
{
    if (stream == stdin) {
        __wcrt_file_initialize_standard(stream, -10, 0, WCRT_FILE_READ);
    } else if (stream == stdout) {
        __wcrt_file_initialize_standard(stream, -11, 1, WCRT_FILE_WRITE);
    } else if (stream == stderr) {
        __wcrt_file_initialize_standard(stream, -12, 2, WCRT_FILE_WRITE);
    }
}

void __wcrt_reset_stream_conversion(FILE *stream)
{
    stream->wide_state.__value = 0;
    stream->wide_state.__bytes = 0;
    stream->wide_state.__state = 0;
    stream->wide_pushback = WEOF;
    stream->has_wide_pushback = 0;
}

int __wcrt_orient_stream(FILE *stream, int mode)
{
    if (stream == NULL) return 0;
    __wcrt_prepare_stream(stream);
    if (stream->orientation == WCRT_ORIENTATION_NONE && mode != 0) {
        stream->orientation = mode > 0 ? WCRT_ORIENTATION_WIDE :
            WCRT_ORIENTATION_BYTE;
        __wcrt_reset_stream_conversion(stream);
    }
    return stream->orientation;
}

int __wcrt_require_orientation(FILE *stream, int orientation)
{
    int actual = __wcrt_orient_stream(stream, orientation);
    if (actual == orientation) return 0;
    stream->error = 1;
    errno = EINVAL;
    return -1;
}

/**
 * @brief Returns the table index of @p stream, or -1 when it is not dynamic.
 *
 * The standard streams live outside the dynamic table and are never claimed
 * or released.
 */
static int wcrt_stream_index(FILE *stream)
{
    uintptr_t offset = (uintptr_t)stream - (uintptr_t)wcrt_streams;
    if (offset >= sizeof(wcrt_streams) || offset % sizeof(FILE) != 0) {
        return -1;
    }
    return (int)(offset / sizeof(FILE));
}

static int wcrt_file_slot(FILE *stream)
{
    int index;
    if (stream == stdin) return 0;
    if (stream == stdout) return 1;
    if (stream == stderr) return 2;
    index = wcrt_stream_index(stream);
    return index < 0 ? -1 : index + 3;
}

static struct wcrt_lock *wcrt_file_lock(FILE *stream)
{
    int slot = wcrt_file_slot(stream);
    return slot < 0 ? NULL : &wcrt_file_locks[slot];
}

int *__cdecl __p__commode(void)
{
    return &wcrt_commode;
}

static void wcrt_set_stream_commit(FILE *stream, const char *mode)
{
    int commit = WCRT_NO_COMMIT;
    if (mode && (strchr(mode, 'c') ||
        ((wcrt_commode & WCRT_MS_IOCOMMIT) && !strchr(mode, 'n')))) {
        commit = stream->flags & WCRT_FILE_WRITE ? WCRT_COMMIT_WRITE
                                                 : WCRT_COMMIT_READ;
    }
    if (__wcrt_lock_acquire(&wcrt_stream_lock) == 0) {
        wcrt_commit_streams[wcrt_file_slot(stream)] = (unsigned char)commit;
        __wcrt_lock_release(&wcrt_stream_lock);
    }
}

int __wcrt_lock_stream(FILE *stream)
{
    struct wcrt_lock *lock = wcrt_file_lock(stream);
    if (lock == NULL) {
        errno = EINVAL;
        return -1;
    }
    if (__wcrt_lock_acquire(lock) != 0) {
        errno = ENOMEM;
        return -1;
    }
    return 0;
}

void __wcrt_unlock_stream(FILE *stream)
{
    __wcrt_lock_release(wcrt_file_lock(stream));
}

void __cdecl _lock_file(FILE *stream)
{
    /* The void API cannot report a failure to acquire a valid stream. */
    if (__wcrt_lock_stream(stream) != 0) abort();
}

void __cdecl _unlock_file(FILE *stream)
{
    __wcrt_unlock_stream(stream);
}

/**
 * @brief Claims an unused dynamic stream slot for the calling thread.
 *
 * The slot is marked in use before the stream is opened, so it cannot be
 * handed to another thread while this caller prepares it. Every successful
 * claim shall be matched by wcrt_release_stream once the stream is closed or
 * its preparation has failed.
 *
 * @return The claimed stream, or a null pointer when the table is full or the
 *     table lock is unavailable.
 */
static FILE *wcrt_allocate_stream(void)
{
    int index;
    FILE *stream = NULL;

    if (__wcrt_lock_acquire(&wcrt_stream_lock) != 0) {
        return NULL;
    }
    for (index = 0; index < FOPEN_MAX; ++index) {
        if (!wcrt_stream_used[index]) {
            wcrt_stream_used[index] = 1;
            stream = &wcrt_streams[index];
            break;
        }
    }
    __wcrt_lock_release(&wcrt_stream_lock);
    if (stream == NULL) {
        errno = EMFILE;
    }
    return stream;
}

/**
 * @brief Claims the slot holding @p stream when it is not already claimed.
 *
 * Used by descriptor duplication, which names a target slot rather than
 * requesting any free one.
 *
 * @param stream Stream whose slot is claimed. Standard streams are ignored.
 */
static void wcrt_claim_stream(FILE *stream)
{
    int index = wcrt_stream_index(stream);

    if (index < 0 || __wcrt_lock_acquire(&wcrt_stream_lock) != 0) {
        return;
    }
    wcrt_stream_used[index] = 1;
    __wcrt_lock_release(&wcrt_stream_lock);
}

/**
 * @brief Returns the slot holding @p stream to the free pool.
 *
 * The caller shall have finished with the stream, because the slot may be
 * claimed by another thread as soon as this function returns.
 *
 * @param stream Stream whose slot is released. Standard streams are ignored.
 */
static void wcrt_release_stream(FILE *stream)
{
    int index = wcrt_stream_index(stream);

    if (index < 0 || __wcrt_lock_acquire(&wcrt_stream_lock) != 0) {
        return;
    }
    wcrt_stream_used[index] = 0;
    __wcrt_lock_release(&wcrt_stream_lock);
}

/** @brief Resolves an open WCRT descriptor to its shared stream slot. */
static FILE *wcrt_descriptor_stream(int descriptor)
{
    FILE *stream;
    if (descriptor == 0) stream = stdin;
    else if (descriptor == 1) stream = stdout;
    else if (descriptor == 2) stream = stderr;
    else if (descriptor >= 3 && descriptor < FOPEN_MAX + 3)
        stream = &wcrt_streams[descriptor - 3];
    else return NULL;
    __wcrt_prepare_stream(stream);
    return stream->handle != NULL && stream->descriptor == descriptor ?
        stream : NULL;
}

/** @brief Resolves any representable descriptor to its stream slot. */
static FILE *wcrt_descriptor_slot(int descriptor)
{
    if (descriptor == 0) return stdin;
    if (descriptor == 1) return stdout;
    if (descriptor == 2) return stderr;
    if (descriptor >= 3 && descriptor < FOPEN_MAX + 3)
        return &wcrt_streams[descriptor - 3];
    return NULL;
}

int remove(const char *path)
{
    return __wcrt_file_remove(path);
}

int rename(const char *old_path, const char *new_path)
{
    return __wcrt_file_rename(old_path, new_path);
}

char *tmpnam(char *name)
{
    char *result = name == NULL ? wcrt_temporary_name : name;
    return __wcrt_file_temporary(result) == 0 ? result : NULL;
}

FILE *tmpfile(void)
{
    char path[L_tmpnam];
    FILE *stream;
    if (tmpnam(path) == NULL) {
        return NULL;
    }
    stream = fopen(path, "w+b");
    if (stream == NULL) {
        remove(path);
        return NULL;
    }
    stream->flags |= WCRT_FILE_DELETE;
    strcpy(stream->delete_path, path);
    return stream;
}

FILE *fopen(const char *path, const char *mode)
{
    FILE *stream = wcrt_allocate_stream();
    if (stream == NULL) {
        return NULL;
    }
    if (__wcrt_file_open(stream, path, mode) != 0) {
        wcrt_release_stream(stream);
        return NULL;
    }
    stream->descriptor = (int)(stream - wcrt_streams) + 3;
    wcrt_set_stream_commit(stream, mode);
    return stream;
}

FILE *_wfopen(const wchar_t *path, const wchar_t *mode)
{
    char mode_bytes[5];
    size_t length = 0;
    FILE *stream;
    if (path == NULL || mode == NULL) {
        errno = EINVAL;
        return NULL;
    }
    while (mode[length] != L'\0') {
        if (length == sizeof(mode_bytes) - 1 || mode[length] > 127) {
            errno = EINVAL;
            return NULL;
        }
        mode_bytes[length] = (char)mode[length];
        ++length;
    }
    mode_bytes[length] = '\0';
    stream = wcrt_allocate_stream();
    if (stream == NULL) {
        errno = EMFILE;
        return NULL;
    }
    if (__wcrt_file_open_wide(stream, path, mode_bytes) != 0) {
        wcrt_release_stream(stream);
        return NULL;
    }
    stream->descriptor = (int)(stream - wcrt_streams) + 3;
    wcrt_set_stream_commit(stream, mode_bytes);
    return stream;
}

FILE *_fsopen(const char *path, const char *mode, int sharing)
{
    FILE *stream = wcrt_allocate_stream();
    if (stream == NULL) {
        errno = EMFILE;
        return NULL;
    }
    if (__wcrt_file_open_shared(stream, path, mode, sharing) != 0) {
        wcrt_release_stream(stream);
        return NULL;
    }
    stream->descriptor = (int)(stream - wcrt_streams) + 3;
    wcrt_set_stream_commit(stream, mode);
    return stream;
}

errno_t fopen_s(FILE **stream, const char *path, const char *mode)
{
    if (stream == NULL || path == NULL || mode == NULL) {
        errno = EINVAL;
        return EINVAL;
    }
    *stream = fopen(path, mode);
    if (*stream == NULL) {
        if (errno == 0) errno = ENOENT;
        return errno;
    }
    return 0;
}

static FILE *wcrt_freopen_unlocked(
    const char *path, const char *mode, FILE *stream)
{
    int descriptor;
    if (stream == NULL) {
        return NULL;
    }
    __wcrt_prepare_stream(stream);
    descriptor = stream->descriptor;
    wcrt_set_stream_commit(stream, NULL);
    __wcrt_file_close(stream);
    if (__wcrt_file_open(stream, path, mode) != 0) {
        return NULL;
    }
    stream->descriptor = descriptor;
    wcrt_set_stream_commit(stream, mode);
    return stream;
}

FILE *freopen(const char *path, const char *mode, FILE *stream)
{
    FILE *result;
    if (__wcrt_lock_stream(stream) != 0) return NULL;
    result = wcrt_freopen_unlocked(path, mode, stream);
    __wcrt_unlock_stream(stream);
    if (result == NULL) wcrt_release_stream(stream);
    return result;
}

int fclose(FILE *stream)
{
    int result;
    if (__wcrt_lock_stream(stream) != 0) return EOF;
    __wcrt_prepare_stream(stream);
    wcrt_set_stream_commit(stream, NULL);
    result = __wcrt_file_close(stream);
    __wcrt_unlock_stream(stream);
    wcrt_release_stream(stream);
    return result == 0 ? 0 : EOF;
}

static int wcrt_fileno_unlocked(FILE *stream)
{
    if (stream == NULL) {
        errno = EINVAL;
        return -1;
    }
    __wcrt_prepare_stream(stream);
    if ((stream == stdout || stream == stderr) &&
        (stream->handle == NULL ||
        stream->handle == (void *)(long long)-1)) {
        return -2;
    }
    return stream->descriptor;
}

int _fileno(FILE *stream)
{
    int result;
    if (__wcrt_lock_stream(stream) != 0) return -1;
    result = wcrt_fileno_unlocked(stream);
    __wcrt_unlock_stream(stream);
    return result;
}

int fileno(FILE *stream)
{
    return _fileno(stream);
}

__wcrt_intptr_t _get_osfhandle(int descriptor)
{
    FILE *stream = wcrt_descriptor_stream(descriptor);
    if (stream == NULL) {
        errno = EBADF;
        return (__wcrt_intptr_t)-1;
    }
    return (__wcrt_intptr_t)stream->handle;
}

int _open(const char *path, int flags, ...)
{
    FILE *stream = wcrt_allocate_stream();
    if (stream == NULL) {
        errno = EMFILE;
        return -1;
    }
    if (__wcrt_file_open_flags(stream, path, flags) != 0) {
        wcrt_release_stream(stream);
        return -1;
    }
    stream->descriptor = (int)(stream - wcrt_streams) + 3;
    return stream->descriptor;
}

static int wcrt_open_descriptor(const void *path, int flags, int sharing,
    int permissions, int wide_path)
{
    FILE *stream;
    stream = wcrt_allocate_stream();
    if (stream == NULL) {
        errno = EMFILE;
        return -1;
    }
    if ((wide_path
                ? __wcrt_file_open_wide_flags(stream, path, flags, permissions)
                : __wcrt_file_open_shared_flags(
                      stream, path, flags, sharing, permissions)) != 0) {
        wcrt_release_stream(stream);
        return -1;
    }
    stream->descriptor = (int)(stream - wcrt_streams) + 3;
    return stream->descriptor;
}

int _sopen(const char *path, int flags, int sharing, ...)
{
    int permissions = _S_IREAD | _S_IWRITE;
    if (path == NULL || *path == '\0') {
        errno = EINVAL;
        return -1;
    }
    if (flags & _O_CREAT) {
        va_list arguments;
        va_start(arguments, sharing);
        permissions = va_arg(arguments, int);
        va_end(arguments);
    }
    return wcrt_open_descriptor(path, flags, sharing, permissions, 0);
}

int _wopen(const wchar_t *path, int flags, ...)
{
    int permissions = _S_IREAD | _S_IWRITE;
    if (path == NULL || *path == L'\0') {
        errno = EINVAL;
        return -1;
    }
    if (flags & _O_CREAT) {
        va_list arguments;
        va_start(arguments, flags);
        permissions = va_arg(arguments, int);
        va_end(arguments);
    }
    return wcrt_open_descriptor(path, flags, _SH_DENYNO, permissions, 1);
}

int open(const char *path, int flags, ...)
{
    return _open(path, (flags & ~_O_TEXT) | _O_BINARY);
}

int __wcrt_open_directory_descriptor(const char *path)
{
    FILE *stream = wcrt_allocate_stream();
    if (stream == NULL) {
        errno = EMFILE;
        return -1;
    }
    if (__wcrt_file_open_directory(stream, path) != 0) {
        wcrt_release_stream(stream);
        return -1;
    }
    stream->descriptor = (int)(stream - wcrt_streams) + 3;
    return stream->descriptor;
}

FILE *__wcrt_adopt_file_handle(void *handle, unsigned int flags)
{
    FILE *stream = wcrt_allocate_stream();
    if (stream == NULL) {
        errno = EMFILE;
        return NULL;
    }
    memset(stream, 0, sizeof(*stream));
    stream->handle = handle;
    stream->flags = flags | WCRT_FILE_OWNED | WCRT_FILE_BINARY;
    stream->descriptor = (int)(stream - wcrt_streams) + 3;
    stream->pushback = EOF;
    stream->wide_pushback = WEOF;
    stream->buffering = _IOFBF;
    return stream;
}

int _close(int descriptor)
{
    FILE *stream = wcrt_descriptor_stream(descriptor);
    if (stream == NULL) {
        errno = EBADF;
        return -1;
    }
    return fclose(stream);
}

int close(int descriptor) { return _close(descriptor); }

int _read(int descriptor, void *buffer, unsigned int count)
{
    FILE *stream = wcrt_descriptor_stream(descriptor);
    size_t transferred;
    if (stream == NULL) {
        errno = EBADF;
        return -1;
    }
    if (buffer == NULL && count != 0) {
        errno = EINVAL;
        return -1;
    }
    if ((stream->flags & WCRT_FILE_READ) == 0) {
        errno = EBADF;
        return -1;
    }
    transferred = fread(buffer, 1, count > 0x7fffffffU ?
        0x7fffffffU : count, stream);
    return transferred == 0 && ferror(stream) ? -1 : (int)transferred;
}

int _write(int descriptor, const void *buffer, unsigned int count)
{
    FILE *stream = wcrt_descriptor_stream(descriptor);
    size_t transferred;
    if (stream == NULL) {
        errno = EBADF;
        return -1;
    }
    if (buffer == NULL && count != 0) {
        errno = EINVAL;
        return -1;
    }
    if ((stream->flags & WCRT_FILE_WRITE) == 0) {
        errno = EBADF;
        return -1;
    }
    transferred = fwrite(buffer, 1, count > 0x7fffffffU ?
        0x7fffffffU : count, stream);
    return transferred == 0 && ferror(stream) ? -1 : (int)transferred;
}

ssize_t read(int descriptor, void *buffer, size_t count)
{
    return (ssize_t)_read(descriptor, buffer,
        count > 0x7fffffffU ? 0x7fffffffU : (unsigned int)count);
}

ssize_t write(int descriptor, const void *buffer, size_t count)
{
    return (ssize_t)_write(descriptor, buffer,
        count > 0x7fffffffU ? 0x7fffffffU : (unsigned int)count);
}

static long long wcrt_descriptor_seek(int descriptor, long long offset,
    int origin)
{
    FILE *stream = wcrt_descriptor_stream(descriptor);
    long long position;
    if (stream == NULL) {
        errno = EBADF;
        return -1;
    }
    if (__wcrt_file_seek(stream, offset, origin, &position) != 0) return -1;
    stream->end_of_file = 0;
    stream->pushback = EOF;
    __wcrt_reset_stream_conversion(stream);
    return position;
}

long _lseek(int descriptor, long offset, int origin)
{
    long long result = wcrt_descriptor_seek(descriptor, offset, origin);
    if (result > 2147483647LL || result < -2147483647LL - 1LL) {
        errno = EFBIG;
        return -1;
    }
    return (long)result;
}

long _tell(int descriptor) { return _lseek(descriptor, 0, SEEK_CUR); }

/** @brief Uses the shared seek path for the Microsoft 64-bit interface. */
wcrt_ms_int64 _lseeki64(int descriptor, wcrt_ms_int64 offset, int origin)
{
    return wcrt_descriptor_seek(descriptor, offset, origin);
}

/** @brief Queries the native position while retaining stream state. */
wcrt_ms_int64 _telli64(int descriptor)
{
    FILE *stream = wcrt_descriptor_stream(descriptor);
    long long position;
    if (stream == NULL) {
        errno = EBADF;
        return -1;
    }
    if (__wcrt_file_seek(stream, 0, SEEK_CUR, &position) != 0) return -1;
    return position;
}

/** @brief Obtains size through metadata without seeking or reading bytes. */
wcrt_ms_int64 _filelengthi64(int descriptor)
{
    struct _stat64 status;
    if (_fstat64(descriptor, &status) != 0) return -1;
    if ((status.st_mode & S_IFMT) != S_IFREG) {
        errno = ESPIPE;
        return -1;
    }
    if (status.st_size < 0) {
        errno = EIO;
        return -1;
    }
    return status.st_size;
}

/** @brief Resizes a live descriptor through the raw Windows backend. */
int __cdecl ftruncate64(int descriptor, wcrt_ms_int64 size)
{
    FILE *stream = wcrt_descriptor_stream(descriptor);
    if (stream == NULL) { errno = EBADF; return -1; }
    return __wcrt_file_resize(stream, size);
}

int _chsize(int descriptor, long size)
{
    return ftruncate64(descriptor, size);
}

/** @brief Rejects regular-file sizes outside the signed 32-bit return range. */
long _filelength(int descriptor)
{
    wcrt_ms_int64 size = _filelengthi64(descriptor);
    if (size > 2147483647LL) {
        errno = EFBIG;
        return -1;
    }
    return (long)size;
}

off_t lseek(int descriptor, off_t offset, int origin)
{
    return (off_t)wcrt_descriptor_seek(descriptor, offset, origin);
}

wcrt_ms_int64 __cdecl lseek64(int descriptor, wcrt_ms_int64 offset, int origin)
{
    return _lseeki64(descriptor, offset, origin);
}

int _commit(int descriptor)
{
    FILE *stream = wcrt_descriptor_stream(descriptor);
    if (stream == NULL) {
        errno = EBADF;
        return -1;
    }
    return __wcrt_file_flush(stream);
}

int fsync(int descriptor) { return _commit(descriptor); }

int _isatty(int descriptor)
{
    FILE *stream = wcrt_descriptor_stream(descriptor);
    if (stream == NULL) {
        errno = EBADF;
        return 0;
    }
    return __wcrt_file_is_terminal(stream);
}

int isatty(int descriptor) { return _isatty(descriptor); }

int _setmode(int descriptor, int mode)
{
    FILE *stream = wcrt_descriptor_stream(descriptor);
    int previous;
    if (stream == NULL) {
        errno = EBADF;
        return -1;
    }
    if (mode != _O_TEXT && mode != _O_BINARY) {
        errno = EINVAL;
        return -1;
    }
    previous = (stream->flags & WCRT_FILE_BINARY) ? _O_BINARY : _O_TEXT;
    if (mode == _O_BINARY) stream->flags |= WCRT_FILE_BINARY;
    else stream->flags &= ~WCRT_FILE_BINARY;
    return previous;
}

static FILE *wcrt_fdopen_unlocked(
    FILE *stream, int descriptor, const char *mode)
{
    const char *commit;
    __wcrt_prepare_stream(stream);
    if (stream->handle == NULL || stream->descriptor != descriptor) {
        errno = EBADF;
        return NULL;
    }
    else if (mode == NULL || *mode == '\0' ||
        ((*mode == 'r') && (stream->flags & WCRT_FILE_READ) == 0) ||
        ((*mode == 'w' || *mode == 'a') &&
        (stream->flags & WCRT_FILE_WRITE) == 0) ||
        (strchr(mode, '+') != NULL &&
        (stream->flags & (WCRT_FILE_READ | WCRT_FILE_WRITE)) !=
        (WCRT_FILE_READ | WCRT_FILE_WRITE))) {
        errno = EINVAL;
        return NULL;
    }
    if (*mode != 'r' && *mode != 'w' && *mode != 'a') {
        errno = EINVAL;
        return NULL;
    }
    commit = strpbrk(mode, "cn");
    if (commit && strpbrk(commit + 1, "cn")) {
        errno = EINVAL;
        return NULL;
    }
    if (*mode == 'a') stream->flags |= WCRT_FILE_APPEND;
    if (strchr(mode, 'b') != NULL) stream->flags |= WCRT_FILE_BINARY;
    wcrt_set_stream_commit(stream, mode);
    return stream;
}

FILE *_fdopen(int descriptor, const char *mode)
{
    FILE *stream = wcrt_descriptor_slot(descriptor);
    FILE *result;
    if (stream == NULL) {
        errno = EBADF;
        return NULL;
    }
    if (__wcrt_lock_stream(stream) != 0) return NULL;
    result = wcrt_fdopen_unlocked(stream, descriptor, mode);
    __wcrt_unlock_stream(stream);
    return result;
}

FILE *fdopen(int descriptor, const char *mode)
{
    return _fdopen(descriptor, mode);
}

int _dup2(int descriptor, int target)
{
    FILE *source = wcrt_descriptor_stream(descriptor);
    FILE *destination = wcrt_descriptor_slot(target);
    int was_open;
    int result;
    if (source == NULL || destination == NULL) {
        errno = EBADF;
        return -1;
    }
    if (descriptor == target) return 0;
    if (__wcrt_lock_stream(destination) != 0) return -1;
    was_open = destination->handle != NULL;
    wcrt_claim_stream(destination);
    result = __wcrt_file_duplicate(source, destination);
    if (result == 0) destination->descriptor = target;
    __wcrt_unlock_stream(destination);
    if (result != 0 && !was_open) wcrt_release_stream(destination);
    return result;
}

int _dup(int descriptor)
{
    FILE *source = wcrt_descriptor_stream(descriptor);
    FILE *destination;
    int target;
    if (source == NULL) {
        errno = EBADF;
        return -1;
    }
    destination = wcrt_allocate_stream();
    if (destination == NULL) {
        errno = EMFILE;
        return -1;
    }
    target = (int)(destination - wcrt_streams) + 3;
    if (__wcrt_file_duplicate(source, destination) != 0) {
        wcrt_release_stream(destination);
        return -1;
    }
    destination->descriptor = target;
    return target;
}

int dup(int descriptor) { return _dup(descriptor); }

int dup2(int descriptor, int target)
{
    return _dup2(descriptor, target) == 0 ? target : -1;
}

int _pipe(int descriptors[2], unsigned int size, int text_mode)
{
    FILE *reader = NULL;
    FILE *writer = NULL;
    int index;
    if (descriptors == NULL ||
        (text_mode & ~(_O_TEXT | _O_BINARY)) != 0 ||
        ((text_mode & _O_TEXT) && (text_mode & _O_BINARY))) {
        errno = EINVAL;
        return -1;
    }
    if (__wcrt_lock_acquire(&wcrt_stream_lock) != 0) {
        errno = EMFILE;
        return -1;
    }
    for (index = 0; index < FOPEN_MAX; ++index) {
        if (wcrt_stream_used[index]) continue;
        wcrt_stream_used[index] = 1;
        if (reader == NULL) reader = &wcrt_streams[index];
        else {
            writer = &wcrt_streams[index];
            break;
        }
    }
    __wcrt_lock_release(&wcrt_stream_lock);
    if (writer == NULL) {
        if (reader != NULL) wcrt_release_stream(reader);
        errno = EMFILE;
        return -1;
    }
    if (__wcrt_file_create_pipe(reader, writer, size,
        (text_mode & _O_BINARY) != 0) != 0) {
        wcrt_release_stream(reader);
        wcrt_release_stream(writer);
        return -1;
    }
    reader->descriptor = (int)(reader - wcrt_streams) + 3;
    writer->descriptor = (int)(writer - wcrt_streams) + 3;
    descriptors[0] = reader->descriptor;
    descriptors[1] = writer->descriptor;
    return 0;
}

int pipe(int descriptors[2])
{
    return _pipe(descriptors, 0, _O_BINARY);
}

static int wcrt_flush_stream(FILE *stream, int writable_only)
{
    int mode = WCRT_NO_COMMIT;
    int result = 0;
    if (__wcrt_lock_stream(stream) != 0) return EOF;
    if (__wcrt_lock_acquire(&wcrt_stream_lock) == 0) {
        mode = wcrt_commit_streams[wcrt_file_slot(stream)];
        __wcrt_lock_release(&wcrt_stream_lock);
    }
    if (mode == WCRT_COMMIT_WRITE ||
        (!writable_only && mode == WCRT_COMMIT_READ)) {
        if (__wcrt_file_flush(stream) != 0) {
            errno = EBADF;
            result = EOF;
        }
    }
    __wcrt_unlock_stream(stream);
    return result;
}

int fflush(FILE *stream)
{
    unsigned char modes[FOPEN_MAX + 3];
    int slot;
    int result = 0;
    /* Ordinary writes go directly to the backend. Only commit-mode
     * streams need a filesystem call. */
    if (stream != NULL) return wcrt_flush_stream(stream, 0);
    if (__wcrt_lock_acquire(&wcrt_stream_lock) != 0) {
        errno = ENOMEM;
        return EOF;
    }
    memcpy(modes, wcrt_commit_streams, sizeof(modes));
    __wcrt_lock_release(&wcrt_stream_lock);
    for (slot = 0; slot < FOPEN_MAX + 3; ++slot) {
        if (modes[slot] == WCRT_COMMIT_WRITE &&
            wcrt_flush_stream(wcrt_descriptor_slot(slot), 1) == EOF)
            result = EOF;
    }
    return result;
}

int setvbuf(FILE *stream, char *buffer, int mode, size_t size)
{
    if (mode != _IOFBF && mode != _IOLBF && mode != _IONBF) return -1;
    if (__wcrt_lock_stream(stream) != 0) return -1;
    stream->buffer = buffer;
    stream->buffer_size = size;
    stream->buffering = mode;
    __wcrt_unlock_stream(stream);
    return 0;
}

void setbuf(FILE *stream, char *buffer)
{
    setvbuf(stream, buffer, buffer == NULL ? _IONBF : _IOFBF, BUFSIZ);
}

static int wcrt_ungetc_unlocked(int character, FILE *stream);

static int wcrt_fgetc_unlocked(FILE *stream)
{
    unsigned char character;
    size_t transferred;
    if (stream == NULL) {
        return EOF;
    }
    __wcrt_prepare_stream(stream);
    if (__wcrt_require_orientation(stream, WCRT_ORIENTATION_BYTE) != 0) {
        return EOF;
    }
    if (!(stream->flags & WCRT_FILE_READ)) {
        stream->error = 1;
        return EOF;
    }
    if (stream->pushback != EOF) {
        int result = stream->pushback;
        stream->pushback = EOF;
        return result;
    }
    if (__wcrt_file_read(stream, &character, 1, &transferred) != 0) {
        stream->error = 1;
        return EOF;
    }
    if (transferred == 0) {
        stream->end_of_file = 1;
        return EOF;
    }
    if (!(stream->flags & WCRT_FILE_BINARY) && character == '\r') {
        int next = wcrt_fgetc_unlocked(stream);
        if (next == '\n') {
            return '\n';
        }
        if (next != EOF) {
            wcrt_ungetc_unlocked(next, stream);
        }
    }
    return character;
}

int fgetc(FILE *stream)
{
    int result;
    if (__wcrt_lock_stream(stream) != 0) return EOF;
    result = wcrt_fgetc_unlocked(stream);
    __wcrt_unlock_stream(stream);
    return result;
}

int getc(FILE *stream)
{
    return fgetc(stream);
}

int getchar(void)
{
    return fgetc(stdin);
}

static int wcrt_ungetc_unlocked(int character, FILE *stream)
{
    if (stream == NULL || character == EOF || stream->pushback != EOF) {
        return EOF;
    }
    if (__wcrt_require_orientation(stream, WCRT_ORIENTATION_BYTE) != 0) {
        return EOF;
    }
    stream->pushback = (unsigned char)character;
    stream->end_of_file = 0;
    return stream->pushback;
}

int ungetc(int character, FILE *stream)
{
    int result;
    if (__wcrt_lock_stream(stream) != 0) return EOF;
    result = wcrt_ungetc_unlocked(character, stream);
    __wcrt_unlock_stream(stream);
    return result;
}

static char *wcrt_fgets_unlocked(char *destination, int count, FILE *stream)
{
    int length = 0;
    int character = 0;
    if (destination == NULL || count <= 0) {
        return NULL;
    }
    while (length + 1 < count &&
           (character = wcrt_fgetc_unlocked(stream)) != EOF) {
        destination[length++] = (char)character;
        if (character == '\n') {
            break;
        }
    }
    if (length == 0 && character == EOF) {
        return NULL;
    }
    destination[length] = '\0';
    return destination;
}

char *fgets(char *destination, int count, FILE *stream)
{
    char *result;
    if (__wcrt_lock_stream(stream) != 0) return NULL;
    result = wcrt_fgets_unlocked(destination, count, stream);
    __wcrt_unlock_stream(stream);
    return result;
}

static char *wcrt_gets_unlocked(char *destination)
{
    int character;
    char *cursor = destination;
    if (destination == NULL) {
        return NULL;
    }
    while (
        (character = wcrt_fgetc_unlocked(stdin)) != EOF && character != '\n') {
        *cursor++ = (char)character;
    }
    if (cursor == destination && character == EOF) {
        return NULL;
    }
    *cursor = '\0';
    return destination;
}

char *gets(char *destination)
{
    char *result;
    if (__wcrt_lock_stream(stdin) != 0) return NULL;
    result = wcrt_gets_unlocked(destination);
    __wcrt_unlock_stream(stdin);
    return result;
}

static int wcrt_fputc_unlocked(int character, FILE *stream)
{
    unsigned char byte = (unsigned char)character;
    size_t transferred;
    if (stream == NULL) {
        return EOF;
    }
    __wcrt_prepare_stream(stream);
    if (__wcrt_require_orientation(stream, WCRT_ORIENTATION_BYTE) != 0) {
        return EOF;
    }
    if (!(stream->flags & WCRT_FILE_WRITE)) {
        stream->error = 1;
        return EOF;
    }
    if (!(stream->flags & WCRT_FILE_BINARY) && byte == '\n') {
        unsigned char carriage_return = '\r';
        if (__wcrt_file_write(stream, &carriage_return, 1, &transferred) != 0 ||
            transferred != 1) {
            stream->error = 1;
            return EOF;
        }
    }
    if (__wcrt_file_write(stream, &byte, 1, &transferred) != 0 ||
        transferred != 1) {
        stream->error = 1;
        return EOF;
    }
    return byte;
}

int fputc(int character, FILE *stream)
{
    int result;
    if (__wcrt_lock_stream(stream) != 0) return EOF;
    result = wcrt_fputc_unlocked(character, stream);
    __wcrt_unlock_stream(stream);
    return result;
}

int putc(int character, FILE *stream)
{
    return fputc(character, stream);
}

int putchar(int character)
{
    return fputc(character, stdout);
}

static int wcrt_fputs_unlocked(const char *string, FILE *stream)
{
    while (*string != '\0') {
        if (wcrt_fputc_unlocked((unsigned char)*string++, stream) == EOF) {
            return EOF;
        }
    }
    return 0;
}

int fputs(const char *string, FILE *stream)
{
    int result;
    if (__wcrt_lock_stream(stream) != 0) return EOF;
    result = wcrt_fputs_unlocked(string, stream);
    __wcrt_unlock_stream(stream);
    return result;
}

int puts(const char *string)
{
    int result;
    if (__wcrt_lock_stream(stdout) != 0) return EOF;
    result = wcrt_fputs_unlocked(string, stdout) == EOF ||
        wcrt_fputc_unlocked('\n', stdout) == EOF ? EOF : 0;
    __wcrt_unlock_stream(stdout);
    return result;
}

static size_t wcrt_fread_unlocked(
    void *destination, size_t size, size_t count, FILE *stream)
{
    unsigned char *output = (unsigned char *)destination;
    size_t total;
    size_t index;
    if (size != 0 && count > (size_t)-1 / size) {
        return 0;
    }
    total = size * count;
    if (total == 0 || stream == NULL) return 0;
    __wcrt_prepare_stream(stream);
    if (__wcrt_require_orientation(stream, WCRT_ORIENTATION_BYTE) != 0) {
        return 0;
    }
    if (!(stream->flags & WCRT_FILE_READ)) {
        stream->error = 1;
        return 0;
    }
    if (stream->flags & WCRT_FILE_BINARY) {
        index = 0;
        if (stream->pushback != EOF) {
            output[index++] = (unsigned char)stream->pushback;
            stream->pushback = EOF;
        }
        /* Read directly into the caller's buffer without reading ahead.
         * The backend caps each request to the Windows DWORD limit.
         * Retry short reads until the request, EOF, or an error is reached.
         */
        while (index < total) {
            size_t transferred;
            if (__wcrt_file_read(stream, output + index, total - index,
                &transferred) != 0) {
                stream->error = 1;
                break;
            }
            if (transferred == 0) {
                stream->end_of_file = 1;
                break;
            }
            index += transferred;
        }
        return index / size;
    }
    for (index = 0; index < total; ++index) {
        int character = wcrt_fgetc_unlocked(stream);
        if (character == EOF) {
            break;
        }
        output[index] = (unsigned char)character;
    }
    return size == 0 ? 0 : index / size;
}

size_t fread(void *destination, size_t size, size_t count, FILE *stream)
{
    size_t result;
    if (__wcrt_lock_stream(stream) != 0) return 0;
    result = wcrt_fread_unlocked(destination, size, count, stream);
    __wcrt_unlock_stream(stream);
    return result;
}

static size_t wcrt_fwrite_unlocked(
    const void *source, size_t size, size_t count, FILE *stream)
{
    const unsigned char *input = (const unsigned char *)source;
    size_t total;
    size_t index;
    if (size != 0 && count > (size_t)-1 / size) {
        return 0;
    }
    total = size * count;
    if (total == 0 || stream == NULL) return 0;
    if (__wcrt_require_orientation(stream, WCRT_ORIENTATION_BYTE) != 0)
        return 0;
    if (!(stream->flags & WCRT_FILE_WRITE)) {
        stream->error = 1;
        return 0;
    }
    if (stream->flags & WCRT_FILE_BINARY) {
        index = 0;
        while (index < total) {
            size_t request = total - index;
            size_t transferred;
            int status;
            /* Keep writes usable on pipes with native request limits. */
            if (request > 65536U) request = 65536U;
            status =
                __wcrt_file_write(stream, input + index, request, &transferred);
            index += transferred;
            if (status != 0 || transferred == 0) {
                stream->error = 1;
                break;
            }
        }
        return index / size;
    }
    for (index = 0; index < total; ++index) {
        if (wcrt_fputc_unlocked(input[index], stream) == EOF) {
            break;
        }
    }
    return index / size;
}

size_t fwrite(const void *source, size_t size, size_t count, FILE *stream)
{
    size_t result;
    if (__wcrt_lock_stream(stream) != 0) return 0;
    result = wcrt_fwrite_unlocked(source, size, count, stream);
    __wcrt_unlock_stream(stream);
    return result;
}

static int wcrt_fgetpos_unlocked(FILE *stream, fpos_t *position)
{
    long long current;
    __wcrt_prepare_stream(stream);
    if (position == NULL || __wcrt_file_seek(stream, 0, SEEK_CUR,
        &current) != 0) {
        return -1;
    }
    *position = current - (stream->pushback != EOF ||
        stream->has_wide_pushback ? 1 : 0);
    return 0;
}

int fgetpos(FILE *stream, fpos_t *position)
{
    int result;
    if (__wcrt_lock_stream(stream) != 0) return -1;
    result = wcrt_fgetpos_unlocked(stream, position);
    __wcrt_unlock_stream(stream);
    return result;
}

static int wcrt_seek_stream_unlocked(FILE *stream, wcrt_ms_int64 offset,
    int origin)
{
    __wcrt_prepare_stream(stream);
    if (__wcrt_file_seek(stream, offset, origin, NULL) != 0) {
        stream->error = 1;
        return -1;
    }
    stream->end_of_file = 0;
    stream->pushback = EOF;
    __wcrt_reset_stream_conversion(stream);
    return 0;
}

static int wcrt_seek_stream(FILE *stream, wcrt_ms_int64 offset, int origin)
{
    int result;
    if (__wcrt_lock_stream(stream) != 0) return -1;
    result = wcrt_seek_stream_unlocked(stream, offset, origin);
    __wcrt_unlock_stream(stream);
    return result;
}

int fseek(FILE *stream, long offset, int origin)
{
    return wcrt_seek_stream(stream, offset, origin);
}

int __cdecl fseeko64(FILE *stream, wcrt_ms_int64 offset, int origin)
{
    if (stream == NULL) {
        errno = EINVAL;
        return -1;
    }
    return wcrt_seek_stream(stream, offset, origin);
}

wcrt_ms_int64 __cdecl ftello64(FILE *stream)
{
    fpos_t position;
    if (stream == NULL) {
        errno = EINVAL;
        return -1;
    }
    return fgetpos(stream, &position) == 0 ? position : (wcrt_ms_int64)-1;
}

int _fseeki64(FILE *stream, wcrt_ms_int64 offset, int origin)
{
    return fseeko64(stream, offset, origin);
}

wcrt_ms_int64 _ftelli64(FILE *stream)
{
    return ftello64(stream);
}

static int wcrt_fsetpos_unlocked(FILE *stream, const fpos_t *position)
{
    __wcrt_prepare_stream(stream);
    if (position == NULL || __wcrt_file_seek(stream, *position, SEEK_SET,
        NULL) != 0) {
        return -1;
    }
    stream->end_of_file = 0;
    stream->pushback = EOF;
    __wcrt_reset_stream_conversion(stream);
    return 0;
}

int fsetpos(FILE *stream, const fpos_t *position)
{
    int result;
    if (__wcrt_lock_stream(stream) != 0) return -1;
    result = wcrt_fsetpos_unlocked(stream, position);
    __wcrt_unlock_stream(stream);
    return result;
}

long ftell(FILE *stream)
{
    fpos_t position;
    if (fgetpos(stream, &position) != 0 || position > 2147483647LL ||
        position < -2147483647LL - 1LL) {
        return -1L;
    }
    return (long)position;
}

void rewind(FILE *stream)
{
    if (__wcrt_lock_stream(stream) != 0) return;
    stream->error = 0;
    stream->end_of_file = 0;
    wcrt_seek_stream_unlocked(stream, 0, SEEK_SET);
    __wcrt_unlock_stream(stream);
}

void clearerr(FILE *stream)
{
    if (__wcrt_lock_stream(stream) != 0) return;
    stream->error = 0;
    stream->end_of_file = 0;
    __wcrt_unlock_stream(stream);
}

int feof(FILE *stream)
{
    int result;
    if (__wcrt_lock_stream(stream) != 0) return 0;
    result = stream->end_of_file;
    __wcrt_unlock_stream(stream);
    return result;
}

int ferror(FILE *stream)
{
    int result;
    if (__wcrt_lock_stream(stream) != 0) return 0;
    result = stream->error;
    __wcrt_unlock_stream(stream);
    return result;
}

void perror(const char *prefix)
{
    if (__wcrt_lock_stream(stderr) != 0) return;
    if (prefix != NULL && *prefix != '\0') {
        wcrt_fputs_unlocked(prefix, stderr);
        wcrt_fputs_unlocked(": ", stderr);
    }
    wcrt_fputs_unlocked(strerror(errno), stderr);
    wcrt_fputc_unlocked('\n', stderr);
    __wcrt_unlock_stream(stderr);
}
