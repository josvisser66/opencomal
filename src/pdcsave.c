/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* File ownership and publication for editable programs. */

#include "pdcglob.h"
#include "pdcsqash.h"
#include "pdcexec.h"
#include "pdcmisc.h"

#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#ifdef OS_WIN32
#include <io.h>
#include <windows.h>
#else
#include <unistd.h>
#endif

PRIVATE struct source_blob read_file(const char *path) {
    FILE *fp = fopen(path, "rb");
    long length;
    if (!fp)
        run_error(OPEN_ERR, "File open error: %s", strerror(errno));
    if (fseek(fp, 0, SEEK_END) || (length = ftell(fp)) < 4 ||
        length > MEM_MAX_PAYLOAD || fseek(fp, 0, SEEK_SET)) {
        fclose(fp);
        run_error(SQASH_ERR, "Invalid SAVE file size");
    }
    unsigned char *data = malloc(length);
    if (!data) {
        fclose(fp);
        run_error(MEM_ERR, "Out of memory reading SAVE file");
    }
    int failed = fread(data, 1, length, fp) != (size_t)length ||
                 fgetc(fp) != EOF || ferror(fp);
    if (fclose(fp) || failed) {
        free(data);
        run_error(SQASH_ERR, "Error reading SAVE file");
    }
    return (struct source_blob){data, (size_t)length};
}

PUBLIC struct saved_program source_load(const char *path) {
    struct source_blob file = read_file(path);
    struct mem_pool *scratch = pool_new(), *pool = pool_new();
    struct saved_program result = {.pool = pool};
    jmp_buf saved;

    memcpy(saved, ERRBUF, sizeof(saved));
    if (setjmp(ERRBUF)) {
        memcpy(ERRBUF, saved, sizeof(saved));
        free(file.data);
        pool_free(scratch);
        pool_free(pool);
        longjmp(ERRBUF, ERR_FATAL);
    }
    source_decode(&result, scratch, file);
    memcpy(ERRBUF, saved, sizeof(saved));
    free(file.data);
    pool_free(scratch);
    return result;
}

/* A segment shares the caller's program pool after a successful decode. */
PUBLIC struct comal_line *source_segment(const char *path) {
    struct saved_program segment = source_load(path);
    mem_merge(segment.pool, curenv->program_pool);
    pool_free(segment.pool);
    return segment.root;
}

/* Stage the complete file alongside its destination. Only a successful
 * write and close may replace the previous version. */
PRIVATE void replace_file(const char *path, struct source_blob image, struct mem_pool *scratch) {
    static const char suffix[] = ".XXXXXX";
    char *tmp = mem_alloc_private(scratch, strlen(path) + sizeof(suffix));
    int fd, error = 0;
    strcpy(tmp, path);
    strcat(tmp, suffix);
#ifdef OS_WIN32
    fd = _mktemp_s(tmp, strlen(tmp) + 1) ? -1 :
         _open(tmp, _O_WRONLY | _O_CREAT | _O_EXCL | _O_BINARY, _S_IREAD | _S_IWRITE);
#else
    struct stat st;
    int exists = lstat(path, &st) == 0;
    if (exists && (!S_ISREG(st.st_mode) || access(path, W_OK)))
        run_error(OPEN_ERR, "SAVE requires a writable regular file");
    if (!exists && errno != ENOENT)
        run_error(OPEN_ERR, "Cannot access SAVE destination: %s", strerror(errno));
    fd = mkstemp(tmp);
#endif
    if (fd < 0)
        run_error(OPEN_ERR, "Cannot create SAVE file: %s", strerror(errno));

    size_t pos = 0;
    while (pos < image.size) {
        size_t n = image.size - pos;
        if (n > 65536)
            n = 65536;
        int written = write(fd, image.data + pos, n);
        if (written < 0 && errno == EINTR)
            continue;
        if (written <= 0) {
            error = written ? errno : EIO;
            break;
        }
        pos += written;
    }
#ifndef OS_WIN32
    if (!error && exists && fchmod(fd, st.st_mode & 0777))
        error = errno;
#endif
    if (close(fd) && !error)
        error = errno;
#ifdef OS_WIN32
    if (!error && !MoveFileExA(tmp, path, MOVEFILE_REPLACE_EXISTING))
        error = EACCES;
#else
    if (!error && rename(tmp, path))
        error = errno;
#endif
    if (error) {
        remove(tmp);
        run_error(SQASH_ERR, "Error saving program: %s", strerror(error));
    }
}

PUBLIC void source_save(const char *path) {
    struct mem_pool *scratch;
    jmp_buf saved;

    if (!path || !*path)
        run_error(CMD_ERR, "Missing program name (to SAVE)");
    if (curenv->save_obfus)
        my_printf(MSG_DIALOG, 1, "Saving with obfuscation");
    scratch = pool_new();
    memcpy(saved, ERRBUF, sizeof(saved));
    if (setjmp(ERRBUF)) {
        memcpy(ERRBUF, saved, sizeof(saved));
        pool_free(scratch);
        longjmp(ERRBUF, ERR_FATAL);
    }
    struct source_blob image = source_encode(scratch, curenv->progroot, curenv->save_obfus);
    replace_file(path, image, scratch);
    memcpy(ERRBUF, saved, sizeof(saved));
    pool_free(scratch);
}
