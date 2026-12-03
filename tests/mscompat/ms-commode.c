/**
 * @file ms-commode.c
 * @brief Exercises Microsoft stream commit mode.
 */

#include <errno.h>
#include <fcntl.h>
#include <io.h>
#include <share.h>
#include <stdio.h>

static int flush_fails(FILE *stream)
{
    errno = 0;
    return fflush(stream) == EOF && errno == EBADF;
}

int main(void)
{
    int *mode = __p__commode();
    int descriptor;
    FILE *ordinary;
    FILE *committing;
    FILE *override;
    FILE *disk;
    char path[L_tmpnam];

    if (mode == NULL || mode != __p__commode() || *mode != 0) return 1;
    ordinary = fopen("NUL", "wb");
    if (ordinary == NULL || fflush(ordinary) != 0) return 2;
    *mode = 0x0800;
    committing = fopen("NUL", "wb");
    override = _fsopen("NUL", "wbn", _SH_DENYNO);
    if (committing == NULL || override == NULL) return 3;
    if (fflush(ordinary) != 0 || fflush(override) != 0 ||
        !flush_fails(committing) || !flush_fails(NULL)) return 4;

    *mode = 0;
    if (!flush_fails(committing) || fclose(committing) != 0 ||
        fclose(override) != 0 || fflush(NULL) != 0) return 5;
    committing = _wfopen(L"NUL", L"wb+c");
    if (committing == NULL || !flush_fails(committing) ||
        freopen("NUL", "wb+n", committing) != committing ||
        fflush(committing) != 0 || fclose(committing) != 0) return 6;

    descriptor = _open("NUL", _O_WRONLY | _O_BINARY);
    if (descriptor < 0) return 7;
    committing = _fdopen(descriptor, "wbc");
    if (committing == NULL || !flush_fails(committing) || !flush_fails(NULL) ||
        fclose(committing) != 0 || fflush(NULL) != 0)
        return 8;
    if (fclose(ordinary) != 0) return 9;

    if (tmpnam(path) == NULL) return 10;
    disk = fopen(path, "wbc");
    if (disk == NULL || fputc('x', disk) != 'x' || fflush(disk) != 0 ||
        fclose(disk) != 0) return 11;
    disk = fopen(path, "rbc");
    if (disk == NULL || fgetc(disk) != 'x' || fflush(NULL) != 0 ||
        !flush_fails(disk) || fclose(disk) != 0 || remove(path) != 0) return 12;
    return 0;
}
