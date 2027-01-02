/*
 * POSIX host services behind the platform interface.
 * Copyright (C) 2026 Justin Alan Bass.
 * SPDX-License-Identifier: AGPL-3.0-or-later; see LICENSE.
 * No warranty; see LICENSE.
 */
#include "makocode_platform.hpp"

#if INCLUDES
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/select.h>
#include <sys/types.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#endif

#if INCLUDES
struct MakoPlatformDirectory {
    DIR* handle;
};

namespace {

volatile sig_atomic_t password_prompt_signal = 0;

void password_prompt_signal_handler(int signal_number) {
    password_prompt_signal = signal_number;
}

bool write_terminal_text(int fd, const char* text, size_t length) {
    size_t written = 0u;
    while (written < length) {
#ifdef MAKOCODE_TEST_BUILD
        ssize_t result;
        if (::getenv("MAKOCODE_TEST_EINTR_TERMINAL_WRITE")) {
            ::unsetenv("MAKOCODE_TEST_EINTR_TERMINAL_WRITE");
            errno = EINTR; // LCOV_EXCL_BR_LINE
            result = -1;
        } else if (written + 1u == length && length == 1u &&
                   ::getenv("MAKOCODE_TEST_FAIL_PASSWORD_NEWLINE_WRITE")) {
            ::unsetenv("MAKOCODE_TEST_FAIL_PASSWORD_NEWLINE_WRITE");
            errno = EIO;
            result = -1;
        } else {
            size_t request = length - written;
            const char* max_write_text = ::getenv("MAKOCODE_TEST_TERMINAL_WRITE_MAX");
            if (max_write_text) {
                unsigned long max_write = ::strtoul(max_write_text, nullptr, 10);
                if (max_write && request > max_write) request = (size_t)max_write;
            }
            result = ::write(fd, text + written, request);
        }
#else
        ssize_t result = ::write(fd, text + written, length - written);
#endif
        if (result < 0 && errno == EINTR) continue;
        if (result <= 0) return false;
        written += (size_t)result;
    }
    return true;
}

} // namespace

#ifdef MAKOCODE_TEST_BUILD
extern "C" void* makocode_test_malloc(size_t size);
extern "C" void makocode_test_free(void* ptr);
extern "C" char* makocode_test_last_realpath_result;
#endif

extern "C" void* makocode_platform_malloc(size_t size) {
#ifdef MAKOCODE_TEST_BUILD
    return makocode_test_malloc(size);
#else
    return ::malloc(size);
#endif
}

extern "C" void* makocode_platform_realloc(void* ptr, size_t size) {
    return ::realloc(ptr, size);
}

extern "C" void makocode_platform_free(void* ptr) noexcept {
#ifdef MAKOCODE_TEST_BUILD
    makocode_test_free(ptr); // LCOV_EXCL_BR_LINE
#else
    ::free(ptr); // LCOV_EXCL_BR_LINE
#endif
}

extern "C" ptrdiff_t makocode_platform_read(int fd, void* buffer, size_t count) {
#ifdef MAKOCODE_TEST_BUILD
    if (::getenv("MAKOCODE_TEST_FAIL_NEXT_READ")) {
        ::unsetenv("MAKOCODE_TEST_FAIL_NEXT_READ");
        errno = EIO;
        return -1;
    }
#endif
    ssize_t result;
    do {
#ifdef MAKOCODE_TEST_BUILD
        if (::getenv("MAKOCODE_TEST_EINTR_NEXT_READ")) {
            ::unsetenv("MAKOCODE_TEST_EINTR_NEXT_READ");
            errno = EINTR;
            result = -1;
        } else {
            result = ::read(fd, buffer, count);
        }
#else
        result = ::read(fd, buffer, count);
#endif
    } while (result < 0 && errno == EINTR);
    return (ptrdiff_t)result;
}

extern "C" ptrdiff_t makocode_platform_write(int fd, const void* buffer, size_t count) noexcept {
#ifdef MAKOCODE_TEST_BUILD
    if (fd > STDERR_FILENO && ::getenv("MAKOCODE_TEST_FAIL_FILE_WRITE")) {
        errno = ENOSPC; // LCOV_EXCL_BR_LINE
        return -1;
    }
    const char* fail_write_at = ::getenv("MAKOCODE_TEST_FAIL_FILE_WRITE_AT"); // LCOV_EXCL_BR_LINE
    if (fd > STDERR_FILENO && fail_write_at) {
        static unsigned long file_write_count = 0ul;
        file_write_count += 1ul;
        unsigned long requested_write = ::strtoul(fail_write_at, nullptr, 10); // LCOV_EXCL_BR_LINE
        if (requested_write && file_write_count == requested_write) {
            errno = ENOSPC; // LCOV_EXCL_BR_LINE
            return -1;
        }
    }
#endif
    ssize_t result;
    do {
#ifdef MAKOCODE_TEST_BUILD
        if (::getenv("MAKOCODE_TEST_EINTR_NEXT_WRITE")) { // LCOV_EXCL_BR_LINE
            ::unsetenv("MAKOCODE_TEST_EINTR_NEXT_WRITE"); // LCOV_EXCL_BR_LINE
            errno = EINTR;
            result = -1;
        } else {
            result = ::write(fd, buffer, count); // LCOV_EXCL_BR_LINE
        }
#else
        result = ::write(fd, buffer, count); // LCOV_EXCL_BR_LINE
#endif
    } while (result < 0 && errno == EINTR);
    return (ptrdiff_t)result;
}

extern "C" int makocode_platform_open(const char* path, int flags, ...) {
#ifdef MAKOCODE_TEST_BUILD
    if ((flags & MAKOCODE_OPEN_EXCLUSIVE) && ::getenv("MAKOCODE_TEST_FAIL_EXCLUSIVE_OPEN")) {
        errno = EEXIST;
        return -1;
    }
    const char* failed_path = ::getenv("MAKOCODE_TEST_FAIL_OPEN_FILE");
    if ((flags & MAKOCODE_OPEN_READ) && failed_path && path &&
        ::strcmp(failed_path, path) == 0) {
        errno = EACCES;
        return -1;
    }
    const char* failed_second_path = ::getenv("MAKOCODE_TEST_FAIL_SECOND_OPEN_FILE");
    if ((flags & MAKOCODE_OPEN_READ) && failed_second_path && path &&
        ::strcmp(failed_second_path, path) == 0) {
        static unsigned matching_opens = 0;
        if (++matching_opens == 2) {
            errno = EACCES;
            return -1;
        }
    }
#endif
    int native_flags = 0;
    if (flags & MAKOCODE_OPEN_READ) native_flags |= O_RDONLY;
    if (flags & MAKOCODE_OPEN_WRITE) native_flags |= O_WRONLY;
    if (flags & MAKOCODE_OPEN_CREATE) native_flags |= O_CREAT;
    if (flags & MAKOCODE_OPEN_EXCLUSIVE) native_flags |= O_EXCL;
    if (flags & MAKOCODE_OPEN_CREATE) {
        va_list args;
        va_start(args, flags);
        int mode = va_arg(args, int);
        va_end(args);
        return ::open(path, native_flags, (mode_t)mode);
    }
    return ::open(path, native_flags);
}

extern "C" int makocode_platform_create_file(const char* path, int mode) noexcept {
    return ::creat(path, (mode_t)mode); // LCOV_EXCL_BR_LINE
}

extern "C" int makocode_platform_close(int fd) {
#ifdef MAKOCODE_TEST_BUILD
    const char* fail_next = ::getenv("MAKOCODE_TEST_FAIL_NEXT_CLOSE");
    if (fail_next) {
        ::unsetenv("MAKOCODE_TEST_FAIL_NEXT_CLOSE");
        ::close(fd);
        return -1;
    }
    const char* fail_close_at = ::getenv("MAKOCODE_TEST_FAIL_CLOSE_AT");
    if (fail_close_at) {
        static unsigned long close_count = 0ul;
        ++close_count;
        unsigned long requested_close = ::strtoul(fail_close_at, nullptr, 10);
        if (close_count == requested_close) {
            ::close(fd);
            errno = EIO;
            return -1;
        }
    }
#endif
    return ::close(fd);
}

extern "C" int makocode_platform_unlink(const char* path) noexcept {
#ifdef MAKOCODE_TEST_BUILD
    const char* track_unlink = ::getenv("MAKOCODE_TEST_UNLINK_TRACK_FILE");
    if (track_unlink && *track_unlink) { // LCOV_EXCL_BR_LINE
        int tracked = ::open(track_unlink, O_WRONLY | O_CREAT | O_TRUNC, 0600); // LCOV_EXCL_BR_LINE
        char tracked_fd_text[32];
        ::snprintf(tracked_fd_text, sizeof(tracked_fd_text), "%d", tracked);
        ::setenv("MAKOCODE_TEST_UNLINK_TRACKED_FD", tracked_fd_text, 1);
        (void)::close(tracked);
    }
#endif
    return ::unlink(path); // LCOV_EXCL_BR_LINE
}

extern "C" int makocode_platform_stat(const char* path, MakoPlatformFileInfo* info) {
    if (!info) return -1;
    struct stat native_info;
    if (::stat(path, &native_info) != 0) return -1;
    info->is_directory = S_ISDIR(native_info.st_mode);
    info->is_regular = S_ISREG(native_info.st_mode);
    return 0;
}

extern "C" int makocode_platform_is_symlink(const char* path) {
#ifdef MAKOCODE_TEST_BUILD
    const char* failed_path = ::getenv("MAKOCODE_TEST_FAIL_SYMLINK_QUERY_PATH");
    if (failed_path && ::strcmp(path, failed_path) == 0) {
        ::unsetenv("MAKOCODE_TEST_FAIL_SYMLINK_QUERY_PATH");
        return -2;
    }
#endif
    struct stat native_info;
    if (::lstat(path, &native_info) != 0) {
        return errno == ENOENT || errno == ENOTDIR ? -1 : -2;
    }
    return S_ISLNK(native_info.st_mode) ? 1 : 0;
}

extern "C" int makocode_platform_create_directory(const char* path) {
#ifdef MAKOCODE_TEST_BUILD
    const char* disappeared_race_path =
        ::getenv("MAKOCODE_TEST_CREATE_DIR_RACE_DISAPPEAR_PATH");
    if (disappeared_race_path && path && ::strcmp(path, disappeared_race_path) == 0 &&
        ::mkdir(path, 0700) == 0) {
        return ::rmdir(path) == 0 ? 1 : -1;
    }
    const char* race_path = ::getenv("MAKOCODE_TEST_CREATE_DIR_RACE_PATH");
    if (race_path && path && ::strcmp(path, race_path) == 0 &&
        ::mkdir(path, 0700) == 0) {
        return 1;
    }
#endif
    int result = ::mkdir(path, 0700);
#ifdef MAKOCODE_TEST_BUILD
    if (result == 0) {
        const char* swap_path = ::getenv("MAKOCODE_TEST_SWAP_DIR_PATH");
        const char* backup_path = ::getenv("MAKOCODE_TEST_SWAP_DIR_BACKUP");
        const char* target_path = ::getenv("MAKOCODE_TEST_SWAP_DIR_TARGET");
        if (swap_path && backup_path && target_path && ::strcmp(path, swap_path) == 0) {
#ifdef MAKOCODE_TEST_BUILD
            ::setenv("MAKOCODE_TEST_SWAP_DIR_RENAME_ATTEMPTED", "1", 1);
#endif
            if (::rename(swap_path, backup_path) == 0) {
#ifdef MAKOCODE_TEST_BUILD
                ::setenv("MAKOCODE_TEST_SWAP_DIR_SYMLINK_ATTEMPTED", "1", 1);
#endif
                ::symlink(target_path, swap_path);
            }
        }
    }
#endif
    if (result == 0) return 0;
    return errno == EEXIST ? 1 : -1;
}

extern "C" MakoPlatformDirectory* makocode_platform_open_directory(const char* path) {
#ifdef MAKOCODE_TEST_BUILD
    const char* failed_path = ::getenv("MAKOCODE_TEST_FAIL_OPEN_DIRECTORY");
    if (failed_path && ::strcmp(failed_path, path) == 0) return 0;
#endif
    DIR* handle = ::opendir(path);
    if (!handle) return 0;
    MakoPlatformDirectory* directory =
        (MakoPlatformDirectory*)makocode_platform_malloc(sizeof(MakoPlatformDirectory));
    if (!directory) {
        ::closedir(handle);
        return 0;
    }
    directory->handle = handle;
    return directory;
}

extern "C" int makocode_platform_read_directory(MakoPlatformDirectory* directory,
                                                 MakoPlatformDirectoryEntry* entry) {
    if (!directory || !entry) return -1;
    errno = 0;
    struct dirent* native_entry = ::readdir(directory->handle);
    if (!native_entry) return errno ? -1 : 0;
    size_t length = strlen(native_entry->d_name);
    memcpy(entry->name, native_entry->d_name, length + 1u);
    return 1;
}

extern "C" void makocode_platform_close_directory(MakoPlatformDirectory* directory) {
    if (!directory) return;
    ::closedir(directory->handle);
    makocode_platform_free(directory);
}

extern "C" char* makocode_platform_realpath(const char* path) {
    char* resolved = ::realpath(path, 0);
#ifdef MAKOCODE_TEST_BUILD
    makocode_test_last_realpath_result = resolved;
#endif
    return resolved;
}

extern "C" const char* makocode_platform_getenv(const char* name) {
    return ::getenv(name);
}

extern "C" int makocode_platform_snprintf(char* buffer,
                                             size_t size,
                                             const char* format,
                                             ...) noexcept {
    va_list args;
    va_start(args, format);
    int result = ::vsnprintf(buffer, size, format, args);
    va_end(args);
    return result;
}

extern "C" bool makocode_platform_utc_timestamp(char* buffer, size_t capacity) {
#ifdef MAKOCODE_TEST_BUILD
    if (::getenv("MAKOCODE_TEST_FAIL_UTC_TIMESTAMP")) return false;
#endif
    if (!buffer) return false;
    time_t now = ::time(0);
#ifdef MAKOCODE_TEST_BUILD
    if (::getenv("MAKOCODE_TEST_GMTIME_RANGE_FAIL")) now = (time_t)LLONG_MAX;
#endif
    struct tm utc = {};
    if (!::gmtime_r(&now, &utc)) return false;
    size_t length = ::strftime(buffer, capacity, "%Y%m%dT%H%M%SZ", &utc);
    return length > 0u;
}

extern "C" bool makocode_platform_local_timestamp(char* buffer, size_t capacity) {
    if (!buffer) return false;
    time_t now = ::time(0);
#ifdef MAKOCODE_TEST_BUILD
    if (::getenv("MAKOCODE_TEST_LOCALTIME_RANGE_FAIL")) now = (time_t)LLONG_MAX;
#endif
    struct tm local = {};
    if (!::localtime_r(&now, &local)) return false;
    size_t length = ::strftime(buffer,
                               capacity,
                               "makocode_decoded_%Y%m%d%H%M%S.txt",
                               &local);
    return length > 0u;
}

extern "C" bool makocode_platform_secure_random(void* buffer, size_t size) {
    int fd = ::open("/dev/urandom", O_RDONLY);
    if (fd < 0) return false;
    size_t offset = 0u;
    while (offset < size) {
#ifdef MAKOCODE_TEST_BUILD
        ssize_t result;
        if (::getenv("MAKOCODE_TEST_URANDOM_READ_EINTR")) {
            ::unsetenv("MAKOCODE_TEST_URANDOM_READ_EINTR");
            errno = EINTR;
            result = -1;
        } else if (::getenv("MAKOCODE_TEST_URANDOM_READ_FAIL")) {
            ::unsetenv("MAKOCODE_TEST_URANDOM_READ_FAIL");
            errno = EIO;
            result = -1;
        } else {
            result = ::read(fd, (char*)buffer + offset, size - offset);
        }
#else
        ssize_t result = ::read(fd, (char*)buffer + offset, size - offset);
#endif
        if (result < 0 && errno == EINTR) continue;
        if (result <= 0) {
            ::close(fd);
            return false;
        }
        offset += (size_t)result;
    }
    return ::close(fd) == 0;
}

extern "C" bool makocode_platform_read_password(char* buffer,
                                                 size_t capacity,
                                                 size_t* length,
                                                 const char* prompt) {
    if (!buffer || capacity < 2u || !length || !prompt) {
#ifdef MAKOCODE_TEST_BUILD
        ::setenv("MAKOCODE_TEST_PASSWORD_INVALID_ARGUMENT_REJECTED", "1", 1);
#endif
        return false;
    }
    *length = 0u;
    buffer[0] = '\0';
    bool force_no_terminal = false;
#ifdef MAKOCODE_TEST_BUILD
    if (::getenv("MAKOCODE_TEST_PASSWORD_FORCE_NO_TERMINAL")) {
        ::unsetenv("MAKOCODE_TEST_PASSWORD_FORCE_NO_TERMINAL");
        force_no_terminal = true;
        errno = E2BIG;
    }
#endif
    int fd;
#ifdef MAKOCODE_TEST_BUILD
    if (::getenv("MAKOCODE_TEST_PASSWORD_OPEN_TTY_SUCCESS")) {
        ::unsetenv("MAKOCODE_TEST_PASSWORD_OPEN_TTY_SUCCESS");
        fd = ::dup(STDIN_FILENO);
        if (fd >= 0) {
            char opened_fd_text[32];
            ::snprintf(opened_fd_text, sizeof(opened_fd_text), "%d", fd);
            ::setenv("MAKOCODE_TEST_PASSWORD_OPEN_TTY_FD", opened_fd_text, 1);
        }
    } else if (::getenv("MAKOCODE_TEST_PASSWORD_OPEN_TTY_FAIL")) {
        ::unsetenv("MAKOCODE_TEST_PASSWORD_OPEN_TTY_FAIL");
        errno = ENXIO;
        fd = -1;
    } else
#endif
    {
        fd = force_no_terminal ? -1 : ::open("/dev/tty", O_RDWR);
    }
    bool close_fd = fd >= 0;
    if (fd < 0 && !force_no_terminal && ::isatty(STDIN_FILENO)) {
        fd = STDIN_FILENO;
    }
#ifdef MAKOCODE_TEST_BUILD
    if (::getenv("MAKOCODE_TEST_PASSWORD_FORCE_OWNED_STDIN_SOURCE_BEFORE_FORCE_STDIN")) {
        ::unsetenv("MAKOCODE_TEST_PASSWORD_FORCE_OWNED_STDIN_SOURCE_BEFORE_FORCE_STDIN");
        fd = STDIN_FILENO;
        close_fd = true;
    }
    if (::getenv("MAKOCODE_TEST_PASSWORD_FORCE_OWNED_SOURCE_BEFORE_FORCE_STDIN")) {
        ::unsetenv("MAKOCODE_TEST_PASSWORD_FORCE_OWNED_SOURCE_BEFORE_FORCE_STDIN");
        int source_fd;
        if (::getenv("MAKOCODE_TEST_PASSWORD_SOURCE_DUP_FAIL")) {
            ::unsetenv("MAKOCODE_TEST_PASSWORD_SOURCE_DUP_FAIL");
            errno = EMFILE;
            source_fd = -1;
        } else {
            source_fd = ::dup(STDIN_FILENO);
        }
        if (source_fd < 0) return false;
        fd = source_fd;
        close_fd = true;
        char source_fd_text[32];
        ::snprintf(source_fd_text, sizeof(source_fd_text), "%d", source_fd);
        ::setenv("MAKOCODE_TEST_PASSWORD_SOURCE_FD", source_fd_text, 1);
    }
    if (::getenv("MAKOCODE_TEST_PASSWORD_FORCE_OWNED_STDIN_BEFORE_FORCE_STDIN")) {
        ::unsetenv("MAKOCODE_TEST_PASSWORD_FORCE_OWNED_STDIN_BEFORE_FORCE_STDIN");
        if (fd > STDIN_FILENO) ::close(fd);
        fd = STDIN_FILENO;
        close_fd = true;
    }
    if (::getenv("MAKOCODE_TEST_PASSWORD_FORCE_STDIN")) {
        ::unsetenv("MAKOCODE_TEST_PASSWORD_FORCE_STDIN");
        if (close_fd && fd != STDIN_FILENO) ::close(fd);
        fd = STDIN_FILENO;
        close_fd = false;
    }
    if (::getenv("MAKOCODE_TEST_PASSWORD_FORCE_OWNED_STDIN")) {
        ::unsetenv("MAKOCODE_TEST_PASSWORD_FORCE_OWNED_STDIN");
        if (close_fd && fd != STDIN_FILENO) ::close(fd);
        fd = STDIN_FILENO;
        close_fd = true;
    }
    if (::getenv("MAKOCODE_TEST_PASSWORD_FORCE_OWNED_FD")) {
        ::unsetenv("MAKOCODE_TEST_PASSWORD_FORCE_OWNED_FD");
#ifdef MAKOCODE_TEST_BUILD
        int owned_fd;
        if (::getenv("MAKOCODE_TEST_PASSWORD_DUP_FAIL")) {
            ::unsetenv("MAKOCODE_TEST_PASSWORD_DUP_FAIL");
            errno = EMFILE;
            owned_fd = -1;
        } else {
            owned_fd = ::dup(fd);
        }
#else
        int owned_fd = ::dup(fd);
#endif
        if (owned_fd < 0) {
            if (close_fd && fd != STDIN_FILENO) ::close(fd);
            return false;
        }
        if (close_fd && fd != STDIN_FILENO) ::close(fd);
        fd = owned_fd;
        close_fd = true;
        char owned_fd_text[32];
        ::snprintf(owned_fd_text, sizeof(owned_fd_text), "%d", owned_fd);
        ::setenv("MAKOCODE_TEST_PASSWORD_OWNED_FD", owned_fd_text, 1);
    }
#endif
    if (fd < 0) return false;

    struct termios original = {};
    bool have_original_terminal = false;
#ifdef MAKOCODE_TEST_BUILD
    if (::getenv("MAKOCODE_TEST_PASSWORD_TCGETATTR_FAIL")) {
        ::unsetenv("MAKOCODE_TEST_PASSWORD_TCGETATTR_FAIL");
        errno = EIO;
    } else {
        have_original_terminal = ::tcgetattr(fd, &original) == 0;
    }
#else
    have_original_terminal = ::tcgetattr(fd, &original) == 0;
#endif
    if (!have_original_terminal) {
        if (close_fd) ::close(fd);
        return false;
    }
    int original_flags;
#ifdef MAKOCODE_TEST_BUILD
    if (::getenv("MAKOCODE_TEST_PASSWORD_FCNTL_GET_FAIL")) {
        ::unsetenv("MAKOCODE_TEST_PASSWORD_FCNTL_GET_FAIL");
        errno = EIO;
        original_flags = -1;
    } else {
        original_flags = ::fcntl(fd, F_GETFL);
    }
#else
    original_flags = ::fcntl(fd, F_GETFL);
#endif
    bool nonblocking = false;
    if (original_flags >= 0) {
#ifdef MAKOCODE_TEST_BUILD
        if (::getenv("MAKOCODE_TEST_PASSWORD_FCNTL_SET_FAIL")) {
            ::unsetenv("MAKOCODE_TEST_PASSWORD_FCNTL_SET_FAIL");
            errno = EIO;
        } else {
            nonblocking = ::fcntl(fd, F_SETFL, original_flags | O_NONBLOCK) == 0;
        }
#else
        nonblocking = ::fcntl(fd, F_SETFL, original_flags | O_NONBLOCK) == 0;
#endif
    }
    struct sigaction old_actions[5];
    struct sigaction action;
    memset(&action, 0, sizeof(action));
    action.sa_handler = password_prompt_signal_handler;
    sigemptyset(&action.sa_mask);
    const int signals[5] = {SIGINT, SIGTERM, SIGHUP, SIGQUIT, SIGTSTP};
    unsigned long actions_installed = 0u;
    password_prompt_signal = 0;
    for (; actions_installed < 5u; ++actions_installed) {
#ifdef MAKOCODE_TEST_BUILD
        const char* fail_action_at = ::getenv("MAKOCODE_TEST_PASSWORD_SIGACTION_FAIL_AT");
        if (fail_action_at) {
            static unsigned long action_count = 0ul;
            unsigned long requested_action = ::strtoul(fail_action_at, nullptr, 10);
            ++action_count;
            if (requested_action && action_count == requested_action) {
                ::unsetenv("MAKOCODE_TEST_PASSWORD_SIGACTION_FAIL_AT");
                errno = EIO;
                break;
            }
        }
#endif
        if (::sigaction(signals[actions_installed], &action,
                        &old_actions[actions_installed]) != 0) break;
    }
    if (actions_installed != 5u) {
        while (actions_installed) {
            --actions_installed;
            ::sigaction(signals[actions_installed], &old_actions[actions_installed], 0);
        }
        if (close_fd) ::close(fd);
        return false;
    }

    struct termios hidden = original;
    hidden.c_lflag &= (tcflag_t)~(ECHO | ECHONL | ICANON);
    hidden.c_iflag &= (tcflag_t)~(IXON | IXOFF);
    hidden.c_cc[VMIN] = 1;
    hidden.c_cc[VTIME] = 0;
    bool changed;
#ifdef MAKOCODE_TEST_BUILD
    if (::getenv("MAKOCODE_TEST_PASSWORD_SET_TCSETATTR_FAIL")) {
        ::unsetenv("MAKOCODE_TEST_PASSWORD_SET_TCSETATTR_FAIL");
        errno = EIO;
        changed = false;
    } else {
        changed = ::tcsetattr(fd, TCSANOW, &hidden) == 0;
    }
#else
    changed = ::tcsetattr(fd, TCSANOW, &hidden) == 0;
#endif
    bool flushed = false;
    if (nonblocking && changed) {
        int flush_status;
#ifdef MAKOCODE_TEST_BUILD
        if (::getenv("MAKOCODE_TEST_PASSWORD_TRACK_TCFLUSH")) {
            ::setenv("MAKOCODE_TEST_PASSWORD_TCFLUSH_CALLED", "1", 1);
        }
        if (::getenv("MAKOCODE_TEST_PASSWORD_TCFLUSH_FAIL")) {
            ::unsetenv("MAKOCODE_TEST_PASSWORD_TCFLUSH_FAIL");
            errno = EIO;
            flush_status = -1;
        } else {
            flush_status = ::tcflush(fd, TCIFLUSH);
        }
#else
        flush_status = ::tcflush(fd, TCIFLUSH);
#endif
        flushed = flush_status == 0;
    }
    bool ok = nonblocking && changed && flushed &&
              write_terminal_text(fd, prompt, strlen(prompt));
    bool overflow = false;
    size_t used = 0u;
    while (ok && !password_prompt_signal) {
        bool descriptor_too_high = fd >= FD_SETSIZE;
#ifdef MAKOCODE_TEST_BUILD
        if (::getenv("MAKOCODE_TEST_PASSWORD_FORCE_HIGH_FD")) {
            ::unsetenv("MAKOCODE_TEST_PASSWORD_FORCE_HIGH_FD");
            descriptor_too_high = true;
        }
#endif
        if (descriptor_too_high) {
#ifdef MAKOCODE_TEST_BUILD
            if (::getenv("MAKOCODE_TEST_PASSWORD_TRACK_HIGH_FD")) {
                ::setenv("MAKOCODE_TEST_PASSWORD_HIGH_FD_REJECTED", "1", 1);
            }
#endif
            ok = false;
            break;
        }
        fd_set readable;
        FD_ZERO(&readable);
        FD_SET(fd, &readable);
        struct timeval timeout;
        timeout.tv_sec = 0;
        timeout.tv_usec = 100000;
        int ready;
#ifdef MAKOCODE_TEST_BUILD
        if (used > 0u &&
            ::getenv("MAKOCODE_TEST_PASSWORD_SELECT_FAIL_AFTER_READ")) {
            ::unsetenv("MAKOCODE_TEST_PASSWORD_SELECT_FAIL_AFTER_READ");
            errno = EIO;
            ready = -1;
        } else if (::getenv("MAKOCODE_TEST_PASSWORD_SELECT_EINTR")) {
            ::unsetenv("MAKOCODE_TEST_PASSWORD_SELECT_EINTR");
            errno = EINTR;
            ready = -1;
        } else {
            ready = ::select(fd + 1, &readable, 0, 0, &timeout);
        }
#else
        ready = ::select(fd + 1, &readable, 0, 0, &timeout);
#endif
        if (ready < 0) {
            if (errno == EINTR) continue;
            ok = false;
            break;
        }
        if (ready == 0) continue;
#ifdef MAKOCODE_TEST_BUILD
        if (::getenv("MAKOCODE_TEST_PASSWORD_FORCE_SIGNAL_AFTER_READY")) {
            ::unsetenv("MAKOCODE_TEST_PASSWORD_FORCE_SIGNAL_AFTER_READY");
            password_prompt_signal = SIGINT;
        }
#endif
        if (password_prompt_signal) break;
        char ch = '\0';
#ifdef MAKOCODE_TEST_BUILD
        ssize_t result;
        if (::getenv("MAKOCODE_TEST_PASSWORD_READ_EINTR")) {
            ::unsetenv("MAKOCODE_TEST_PASSWORD_READ_EINTR");
            errno = EINTR;
            result = -1;
        } else if (::getenv("MAKOCODE_TEST_PASSWORD_READ_EAGAIN")) {
            ::unsetenv("MAKOCODE_TEST_PASSWORD_READ_EAGAIN");
            errno = EAGAIN;
            result = -1;
        } else if (::getenv("MAKOCODE_TEST_PASSWORD_READ_ERROR")) {
            ::unsetenv("MAKOCODE_TEST_PASSWORD_READ_ERROR");
            ::setenv("MAKOCODE_TEST_PASSWORD_READ_ERROR_INJECTED", "1", 1);
            errno = EIO;
            result = -1;
        } else if (::getenv("MAKOCODE_TEST_PASSWORD_READ_ZERO")) {
            ::unsetenv("MAKOCODE_TEST_PASSWORD_READ_ZERO");
            result = 0;
        } else {
            if (::getenv("MAKOCODE_TEST_PASSWORD_TRACK_READ")) {
                ::setenv("MAKOCODE_TEST_PASSWORD_READ_CALLED", "1", 1);
                ::write(fd, "PASSWORD_READ_CALLED", 20u);
            }
            result = ::read(fd, &ch, 1u);
        }
#else
        ssize_t result = ::read(fd, &ch, 1u);
#endif
        if (result < 0 && errno == EINTR) {
            continue;
        }
        if (result < 0 && errno == EAGAIN) {
#ifdef MAKOCODE_TEST_BUILD
            ::setenv("MAKOCODE_TEST_PASSWORD_READ_RETRY_CALLED", "1", 1);
#endif
            continue;
        }
#if EWOULDBLOCK != EAGAIN
        if (result < 0 && errno == EWOULDBLOCK) {
            continue;
        }
#endif
        if (result != 1) {
            ok = false;
            break;
        }
        if (ch == '\n') break;
        if (ch == original.c_cc[VERASE] || ch == '\b' || ch == '\x7f') {
            if (used) {
                --used;
                while (used && ((unsigned char)buffer[used] & 0xC0u) == 0x80u) --used;
                buffer[used] = '\0';
            }
            continue;
        }
        if (ch == original.c_cc[VKILL] || ch == '\x15') {
            memset(buffer, 0, (size_t)capacity);
            used = 0u;
            continue;
        }
        if (ch == original.c_cc[VEOF] || ch == '\x04') {
            ok = false;
            break;
        }
        if (used + 1u < capacity) buffer[used++] = ch;
        else overflow = true;
    } // LCOV_EXCL_BR_LINE
#ifdef MAKOCODE_TEST_BUILD
    if (ok && ::getenv("MAKOCODE_TEST_PASSWORD_FORCE_TSTP")) {
        ::unsetenv("MAKOCODE_TEST_PASSWORD_FORCE_TSTP");
        password_prompt_signal = SIGTSTP;
    }
#endif

    if (changed) {
#ifdef MAKOCODE_TEST_BUILD
        if (::getenv("MAKOCODE_TEST_PASSWORD_TRACK_RESTORE")) {
            ::setenv("MAKOCODE_TEST_PASSWORD_RESTORE_CALLED", "1", 1);
        }
#endif
        int restored;
        do {
#ifdef MAKOCODE_TEST_BUILD
            if (::getenv("MAKOCODE_TEST_PASSWORD_RESTORE_TCSETATTR_EINTR")) {
                ::unsetenv("MAKOCODE_TEST_PASSWORD_RESTORE_TCSETATTR_EINTR");
                errno = EINTR;
                restored = -1;
            } else if (::getenv("MAKOCODE_TEST_PASSWORD_RESTORE_TCSETATTR_FAIL")) {
                ::unsetenv("MAKOCODE_TEST_PASSWORD_RESTORE_TCSETATTR_FAIL");
                errno = EIO;
                restored = -1;
            } else {
                restored = ::tcsetattr(fd, TCSAFLUSH, &original);
            }
#else
            restored = ::tcsetattr(fd, TCSAFLUSH, &original);
#endif
        } while (restored != 0 && errno == EINTR);
        if (restored != 0) ok = false;
    }
    int restore_flags_status = 0;
    if (nonblocking) {
#ifdef MAKOCODE_TEST_BUILD
        if (::getenv("MAKOCODE_TEST_PASSWORD_TRACK_RESTORE_FCNTL")) {
            write_terminal_text(fd, "RESTORE_FCNTL_CALLED\n", 21u);
        }
        if (::getenv("MAKOCODE_TEST_PASSWORD_RESTORE_FCNTL_FAIL")) {
            ::unsetenv("MAKOCODE_TEST_PASSWORD_RESTORE_FCNTL_FAIL");
            errno = EIO;
            restore_flags_status = -1;
        } else {
            restore_flags_status = ::fcntl(fd, F_SETFL, original_flags);
            if (::getenv("MAKOCODE_TEST_PASSWORD_RESTORE_FCNTL_SYSCALL_FAIL")) {
                ::unsetenv("MAKOCODE_TEST_PASSWORD_RESTORE_FCNTL_SYSCALL_FAIL");
                errno = EIO;
                restore_flags_status = -1;
            }
        }
#else
        restore_flags_status = ::fcntl(fd, F_SETFL, original_flags);
#endif
    }
    if (nonblocking && restore_flags_status != 0) ok = false;
    if (!write_terminal_text(fd, "\n", 1u)) ok = false;
#ifdef MAKOCODE_TEST_BUILD
    if (::getenv("MAKOCODE_TEST_PASSWORD_CLOSE_DESCRIPTOR")) {
        ::unsetenv("MAKOCODE_TEST_PASSWORD_CLOSE_DESCRIPTOR");
        ::close(fd);
        if (!close_fd) ok = false;
    }
#endif
    if (close_fd) ::close(fd);
    for (unsigned long i = 0u; i < 5u; ++i) {
        ::sigaction(signals[i], &old_actions[i], 0);
    }
    if (password_prompt_signal) {
        int signal_number = (int)password_prompt_signal;
        password_prompt_signal = 0;
        if (signal_number == SIGTSTP) ::raise(signal_number);
        ok = false;
    }
    if (overflow || !used) ok = false;
    if (!ok) {
        volatile char* clear = buffer;
        for (unsigned long i = 0u; i < capacity; ++i) clear[i] = 0;
        *length = 0u;
        return false;
    }
    buffer[used] = '\0';
    *length = used;
    return true;
}
#endif
