/*
 * OpenComal -- a free Comal implementation
 *
 * This file is part of the OpenComal package.
 * (c) Copyright 1992-2026 Jos Visser <josvisser66@gmail.com>
 *
 * The OpenComal package is covered by the GNU General Public
 * License. See doc/LICENSE for more information.
 */

/* Windows console and file services, shared by the x86 and x86-64 builds. */

#include "pdcglob.h"
#include "pdccmd.h"
#include "pdcmisc.h"
#include "pdcext.h"
#include "pdcexec.h"

#include <ctype.h>
#include <direct.h>
#include <errno.h>
#include <windows.h>

PRIVATE HANDLE input, output;
PRIVATE DWORD saved_mode;
PRIVATE int keyboard, screen, paged, rows;
PRIVATE int escape;

/* Console input uses records so that a VM escape poll never consumes a
 * character intended for KEY$, INKEY$ or the next line of input. */
#define SPECIAL 256
#define HISTORY 64
PRIVATE char history[HISTORY][MAX_LINELEN];
PRIVATE unsigned history_head, history_count;

PRIVATE void console_mode(void) {
    /* Deliver Ctrl+C as a key. A handler on a separate Windows thread
     * cannot safely unwind an interpreter invocation. */
    DWORD mode = saved_mode & ~(ENABLE_LINE_INPUT | ENABLE_ECHO_INPUT | ENABLE_PROCESSED_INPUT);
    keyboard = SetConsoleMode(input, mode);
}

PUBLIC void sys_init(void) {
    DWORD mode;
    input = GetStdHandle(STD_INPUT_HANDLE);
    output = GetStdHandle(STD_OUTPUT_HANDLE);
    if (GetConsoleMode(input, &saved_mode))
        console_mode();
    screen = GetConsoleMode(output, &mode);
    ext_init();
}

PUBLIC void sys_tini(void) {
    if (keyboard)
        SetConsoleMode(input, saved_mode);
    ext_tini();
}

PUBLIC int sys_system(char *cmd) {
    fflush(stdout);
    if (keyboard)
        SetConsoleMode(input, saved_mode);
    int status = system(cmd);
    if (keyboard)
        console_mode();
    return status;
}

PUBLIC void sys_rand(long *result, long *scale) {
    *result = rand();
    *scale = RAND_MAX;
}

PRIVATE int decode_key(const INPUT_RECORD *record) {
    const KEY_EVENT_RECORD *key = &record->Event.KeyEvent;
    if (record->EventType != KEY_EVENT || !key->bKeyDown)
        return 0;
    if (key->uChar.AsciiChar)
        return (unsigned char)key->uChar.AsciiChar;
    switch (key->wVirtualKeyCode) {
        case VK_HOME: case VK_END: case VK_LEFT: case VK_RIGHT:
        case VK_INSERT: case VK_DELETE: case VK_UP: case VK_DOWN:
            return SPECIAL + key->wVirtualKeyCode;
    }
    return 0;
}

/* Poll, wait indefinitely, or wait for a specified number of seconds.
 * Discard key-up and resize events without restarting a timed wait. */
PRIVATE int read_key(long delay, int editing) {
    if (!keyboard)
        return -1;
    ULONGLONG end = GetTickCount64() + (delay > 0 ? (ULONGLONG)delay * 1000 : 0);
    fflush(stdout);
    for (;;) {
        /* A blocking ReadConsoleInput also activates terminal input in
         * console hosts that only start reading when a read is pending. */
        if (delay >= 0) {
            ULONGLONG now = GetTickCount64();
            ULONGLONG left = now < end ? end - now : 0;
            DWORD timeout = left >= INFINITE ? INFINITE - 1 : (DWORD)left;
            DWORD status = WaitForSingleObject(input, timeout);
            if (status == WAIT_TIMEOUT && GetTickCount64() < end)
                continue;
            if (status != WAIT_OBJECT_0)
                return -1;
        }
        INPUT_RECORD record;
        DWORD count;
        if (!ReadConsoleInputA(input, &record, 1, &count) || !count)
            return -1;
        int key = decode_key(&record);
        if (key && (editing || key < SPECIAL))
            return key;
    }
}

PUBLIC int sys_escape(void) {
    if (escape) {
        escape = 0;
        return 1;
    }
    if (!keyboard)
        return 0;
    /* Avoid a console server round trip for every VM instruction. */
    static ULONGLONG next_poll;
    ULONGLONG now = GetTickCount64();
    if (now < next_poll)
        return 0;
    next_poll = now + 15;
    INPUT_RECORD record;
    DWORD count;
    while (PeekConsoleInputA(input, &record, 1, &count) && count) {
        int key = decode_key(&record);
        if (key && key != 3 && key != 27)
            break;
        if (!ReadConsoleInputA(input, &record, 1, &count) || !count)
            break;
        if (key)
            return 1;
    }
    return 0;
}

PUBLIC char *sys_key(long delay) {
    int key = read_key(delay, 0);
    char result[2] = {key < 0 ? 0 : (char)key, 0};
    return strdup(result);
}

PUBLIC void sys_setpaged(int flag) {
    paged = flag && keyboard && screen;
    rows = 0;
}

PUBLIC void sys_put(int stream, char *buf, long len) {
    if (len < 0)
        len = (long)strlen(buf);
    ext_put(stream, buf, len);
    fwrite(buf, 1, len, stdout);
}

PUBLIC void sys_nl(int stream) {
    ext_nl();
    putchar('\n');
    if (!paged)
        return;
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (!GetConsoleScreenBufferInfo(output, &info))
        return;
    int height = info.srWindow.Bottom - info.srWindow.Top + 1;
    if (++rows >= height - 1) {
        int c = read_key(-1, 1);
        if (c == 3 || c == 27 || c == 'q' || c == 'Q')
            escape = 1;
        rows = c == '\r' ? height - 2 : 0;
    }
}

PUBLIC void sys_page(FILE *f) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (f || !screen)
        return;
    fflush(stdout);
    if (!GetConsoleScreenBufferInfo(output, &info))
        return;
    COORD origin = {0, info.srWindow.Top};
    DWORD cells = (DWORD)info.dwSize.X * (info.srWindow.Bottom - info.srWindow.Top + 1);
    DWORD done;
    FillConsoleOutputCharacterA(output, ' ', cells, origin, &done);
    FillConsoleOutputAttribute(output, info.wAttributes, cells, origin, &done);
    SetConsoleCursorPosition(output, origin);
}

PUBLIC void sys_cursor(FILE *f, long x, long y) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    if (f || !screen)
        return;
    fflush(stdout);
    if (GetConsoleScreenBufferInfo(output, &info) &&
        x >= 0 && x <= info.srWindow.Right - info.srWindow.Left &&
        y >= 0 && y <= info.srWindow.Bottom - info.srWindow.Top) {
        COORD pos = {info.srWindow.Left + x, info.srWindow.Top + y};
        SetConsoleCursorPosition(output, pos);
    }
}

PUBLIC void sys_screen_readjust(void) {
}

PUBLIC int sys_yn(int stream, char *prompt, int default_value) {
    my_put(stream, prompt, -1);
    fflush(stdout);
    int key;
    if (keyboard)
        key = read_key(-1, 1);
    else {
        char answer[80];
        key = fgets(answer, sizeof(answer), stdin) ? answer[0] : -1;
    }
    int yes = key == 'y' || key == 'Y' ||
              ((key < 0 || key == '\r' || key == '\n') && default_value);
    my_printf(stream, 1, yes ? "yes" : "no");
    return yes;
}

/* Repaint only the input line. A line can wrap or scroll the screen at
 * the bottom of the buffer, so derive its origin from the final cursor. */
PRIVATE void redraw(COORD *start, const char *line, int old, int len, int cursor) {
    CONSOLE_SCREEN_BUFFER_INFO info;
    DWORD written;
    if (!screen || !SetConsoleCursorPosition(output, *start))
        return;
    if (len)
        WriteConsoleA(output, line, len, &written, NULL);
    if (!GetConsoleScreenBufferInfo(output, &info) || !info.dwSize.X)
        return;
    if (old > len)
        FillConsoleOutputCharacterA(output, ' ', old - len, info.dwCursorPosition, &written);
    start->Y = info.dwCursorPosition.Y - (start->X + len) / info.dwSize.X;
    int offset = start->X + cursor;
    COORD pos = {offset % info.dwSize.X, start->Y + offset / info.dwSize.X};
    SetConsoleCursorPosition(output, pos);
}

PRIVATE int edit_line(char *line, int capacity, int cursor) {
    char draft[MAX_LINELEN];
    CONSOLE_SCREEN_BUFFER_INFO info;
    COORD start = {0, 0};
    int len = (int)strlen(line);
    int insert = 1;
    unsigned back = 0;
    if (cursor < 0 || cursor > len)
        cursor = len;
    fflush(stdout);
    if (screen && GetConsoleScreenBufferInfo(output, &info))
        start = info.dwCursorPosition;
    redraw(&start, line, 0, len, cursor);

    for (;;) {
        int c = read_key(-1, 1);
        int old = len;
        switch (c) {
            case -1:
                longjmp(RESTART, QUIT);
            case 3: case 27:
                putchar('\n');
                return 1;
            case '\r':
                if (len && (!history_count ||
                    strcmp(history[(history_head + HISTORY - 1) % HISTORY], line))) {
                    strcpy(history[history_head], line);
                    history_head = (history_head + 1) % HISTORY;
                    if (history_count < HISTORY)
                        history_count++;
                }
                redraw(&start, line, old, len, len);
                putchar('\n');
                return 0;
            case SPECIAL + VK_HOME: cursor = 0; break;
            case SPECIAL + VK_END: cursor = len; break;
            case SPECIAL + VK_LEFT: if (cursor) cursor--; break;
            case SPECIAL + VK_RIGHT: if (cursor < len) cursor++; break;
            case SPECIAL + VK_INSERT: insert = !insert; break;
            case SPECIAL + VK_UP:
            case SPECIAL + VK_DOWN:
                if (c == SPECIAL + VK_UP) {
                    if (back == history_count)
                        continue;
                    if (!back)
                        strcpy(draft, line);
                    back++;
                } else {
                    if (!back)
                        continue;
                    back--;
                }
                snprintf(line, capacity, "%s",
                         back ? history[(history_head + HISTORY - back) % HISTORY] : draft);
                cursor = len = (int)strlen(line);
                break;
            case '\b':
                if (!cursor)
                    continue;
                cursor--;
                /* fall through */
            case SPECIAL + VK_DELETE:
                if (cursor < len) {
                    memmove(line + cursor, line + cursor + 1, len - cursor);
                    len--;
                }
                break;
            default:
                if (c < ' ' || c >= SPECIAL)
                    continue;
                if (insert || cursor == len) {
                    if (len >= capacity - 1)
                        continue;
                    memmove(line + cursor + 1, line + cursor, len - cursor + 1);
                    len++;
                }
                line[cursor++] = (char)c;
        }
        redraw(&start, line, old, len, cursor);
    }
}

PUBLIC int sys_get(int stream, char *line, int maxlen, char *prompt) {
    if (ext_get(stream, line, maxlen, prompt))
        return 0;
    if (prompt)
        my_put(stream, prompt, -1);
    fflush(stdout);
    if (keyboard)
        return edit_line(line, maxlen, 0);

    /* Pipes and files have no console events. EOF ends a command script. */
    if (!fgets(line, maxlen, stdin)) {
        if (stream == MSG_DIALOG)
            longjmp(RESTART, QUIT);
        return 1;
    }
    line[strcspn(line, "\r\n")] = 0;
    return 0;
}

PUBLIC int sys_edit(int stream, char *line, int maxlen, int cursor) {
    return keyboard ? edit_line(line, maxlen, cursor) : 1;
}

PUBLIC void *sys_alloc(long size) {
    return size < 0 ? NULL : calloc(1, (size_t)size);
}

PUBLIC void *sys_realloc(void *block, long size) {
    return size < 0 ? NULL : realloc(block, (size_t)size);
}

PUBLIC void sys_free(void *p) {
    free(p);
}

PUBLIC void sys_chdir(char *dir) {
    if (_chdir(dir))
        run_error(DIR_ERR, "%s", strerror(errno));
}

PUBLIC void sys_mkdir(char *dir) {
    if (_mkdir(dir))
        run_error(DIR_ERR, "%s", strerror(errno));
}

PUBLIC void sys_rmdir(char *dir) {
    if (_rmdir(dir))
        run_error(DIR_ERR, "%s", strerror(errno));
}

PUBLIC char *sys_dir_string(void) {
    char *dir = _getcwd(NULL, 0);
    if (!dir)
        run_error(DIRS_ERR, "%s", strerror(errno));
    return dir;
}

PUBLIC char *sys_unit_string(void) {
    char unit[] = "A:";
    int drive = _getdrive();
    if (!drive)
        run_error(SYS_ERR, "No current drive");
    unit[0] += drive - 1;
    return strdup(unit);
}

PUBLIC void sys_unit(char *drive) {
    int letter = toupper((unsigned char)drive[0]);
    if (letter < 'A' || letter > 'Z' || (drive[1] && strcmp(drive + 1, ":")) ||
        _chdrive(letter - 'A' + 1))
        run_error(DIR_ERR, "Invalid drive");
}

PUBLIC void sys_dir(char *pattern) {
    char path[MAX_PATH];
    WIN32_FIND_DATAA entry;
    if (!*pattern)
        pattern = "*";
    DWORD attr = GetFileAttributesA(pattern);
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) {
        if (snprintf(path, sizeof(path), "%s\\*", pattern) >= (int)sizeof(path))
            run_error(DIR_ERR, "Directory path too long");
        pattern = path;
    }
    HANDLE search = FindFirstFileA(pattern, &entry);
    if (search == INVALID_HANDLE_VALUE) {
        if (GetLastError() != ERROR_FILE_NOT_FOUND)
            run_error(DIR_ERR, "Cannot list directory");
        return;
    }
    sys_setpaged(1);
    do {
        if (sys_escape())
            break;
        my_put(MSG_PROGRAM, entry.cFileName, -1);
        if (entry.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            my_put(MSG_PROGRAM, "\\", 1);
        my_nl(MSG_PROGRAM);
    } while (FindNextFileA(search, &entry));
    FindClose(search);
    sys_setpaged(0);
}

PUBLIC int sys_call_scan(struct id_rec *id, struct exp_list *exproot,
                         char *errtext) {
    int rc = ext_call_scan(id, exproot, errtext);
    if (rc == -1) {
        sprintf(errtext, "PROCedure %s not found", id->id_name);
        return 0;
    }
    return rc;
}

PUBLIC int sys_call(struct id_rec *id, struct exp_list *exproot,
                    int calltype, void **result, enum VAL_TYPE *type) {
    return ext_call(id, exproot, calltype, result, type);
}

PUBLIC void sys_number(char *cmd, int has_args, void **result, enum VAL_TYPE *type) {
    if (ext_number(cmd, has_args, result, type) == -1)
        run_error(SYS_ERR, "Unknown SYS() command");
}

PUBLIC void sys_sys_exp(struct exp_list *exproot, void **result,
                        enum VAL_TYPE *type) {
    if (ext_sys_exp(exproot, result, type) == -1)
        run_error(SYS_ERR, "Unknown SYS() command");
}

PUBLIC void sys_syss_exp(struct exp_list *exproot, struct string **result,
                         enum VAL_TYPE *type) {
    if (ext_syss_exp(exproot, result, type) == -1)
        run_error(SYS_ERR, "Unknown SYS$() command");
}

PUBLIC int sys_sys_stat(struct exp_list *exproot) {
    int rc = ext_sys_stat(exproot);
    if (rc == -1)
        run_error(SYS_ERR, "Unknown SYS statement command");
    return rc;
}

PUBLIC void sys_opencomalrc(void) {
    const char *home = getenv("USERPROFILE");
    char filename[MAX_PATH];
    if (!home || snprintf(filename, sizeof(filename), "%s\\.opencomalrc", home) >= (int)sizeof(filename))
        return;
    DWORD attr = GetFileAttributesA(filename);
    if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY))
        do_enter(filename);
}

PUBLIC int sys_quit_allowed(void) {
    return 1;
}
