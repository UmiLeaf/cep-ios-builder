// Win32ToPosix_Compat.cpp - POSIX compatibility layer for Windows P/Invoke calls
// Auto-generated for Casualties Unknown iOS port

#include "il2cpp-config.h"
#include "vm/LastError.h"

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <fnmatch.h>
#include <errno.h>
#include <pthread.h>
#include <string>
#include <unordered_map>
#include <vector>

#if defined(__APPLE__)
#include <stdlib.h>
#endif

// COORD struct for console functions
struct Coord_t1E4827729C7847AACD1D76E6B30C1B28BE77702D {
    int16_t X;
    int16_t Y;
};

// Internal WIN32_FILE_ATTRIBUTE_DATA layout
struct Win32FileAttributeData {
    int32_t dwFileAttributes;
    uint32_t ftCreationTime_low;
    uint32_t ftCreationTime_high;
    uint32_t ftLastAccessTime_low;
    uint32_t ftLastAccessTime_high;
    uint32_t ftLastWriteTime_low;
    uint32_t ftLastWriteTime_high;
    uint32_t nFileSizeHigh;
    uint32_t nFileSizeLow;
};

// Internal WIN32_FIND_DATA layout
struct Win32FindData {
    uint32_t dwFileAttributes;
    uint32_t ftCreationTime_low;
    uint32_t ftCreationTime_high;
    uint32_t ftLastAccessTime_low;
    uint32_t ftLastAccessTime_high;
    uint32_t ftLastWriteTime_low;
    uint32_t ftLastWriteTime_high;
    uint32_t nFileSizeHigh;
    uint32_t nFileSizeLow;
    uint32_t dwReserved0;
    uint32_t dwReserved1;
    uint16_t cFileName[260];
    uint16_t cAlternateFileName[14];
};

static uint32_t posix_to_win32_error(int err) {
    switch (err) {
        case 0: return 0;
        case ENOENT: return 2; // ERROR_FILE_NOT_FOUND
        case ENOTDIR: return 3; // ERROR_PATH_NOT_FOUND
        case EACCES:
        case EPERM: return 5; // ERROR_ACCESS_DENIED
        case EBADF: return 6; // ERROR_INVALID_HANDLE
        case ENOMEM: return 8; // ERROR_NOT_ENOUGH_MEMORY
        case EEXIST: return 183; // ERROR_ALREADY_EXISTS
        case EINVAL: return 87; // ERROR_INVALID_PARAMETER
        case ENOSPC: return 112; // ERROR_DISK_FULL
        case ENAMETOOLONG: return 206; // ERROR_FILENAME_EXCED_RANGE
        case ENOTEMPTY: return 145; // ERROR_DIR_NOT_EMPTY
        case EBUSY: return 32; // ERROR_SHARING_VIOLATION
        case EXDEV: return 17; // ERROR_NOT_SAME_DEVICE
        case EISDIR: return 5;
        default: return 2;
    }
}

static void set_win32_last_error(uint32_t code) {
    errno = (int)code;
    il2cpp::vm::LastError::SetLastError(code);
}

static std::string utf16_to_utf8(const uint16_t* u16) {
    if (!u16) return "";
    std::string u8;
    while (*u16) {
        uint32_t cp = *u16++;
        if (cp >= 0xD800 && cp <= 0xDBFF) {
            if (*u16 >= 0xDC00 && *u16 <= 0xDFFF) {
                cp = 0x10000 + ((cp - 0xD800) << 10) + (*u16++ - 0xDC00);
            }
        }
        if (cp < 0x80) {
            u8.push_back((char)cp);
        } else if (cp < 0x800) {
            u8.push_back((char)(0xC0 | (cp >> 6)));
            u8.push_back((char)(0x80 | (cp & 0x3F)));
        } else if (cp < 0x10000) {
            u8.push_back((char)(0xE0 | (cp >> 12)));
            u8.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
            u8.push_back((char)(0x80 | (cp & 0x3F)));
        } else {
            u8.push_back((char)(0xF0 | (cp >> 18)));
            u8.push_back((char)(0x80 | ((cp >> 12) & 0x3F)));
            u8.push_back((char)(0x80 | ((cp >> 6) & 0x3F)));
            u8.push_back((char)(0x80 | (cp & 0x3F)));
        }
    }
    return u8;
}

static void utf8_to_utf16(const std::string& u8, uint16_t* out, int max_chars) {
    if (!out || max_chars <= 0) return;
    int out_idx = 0;
    size_t i = 0;
    while (i < u8.size() && out_idx < max_chars - 1) {
        uint32_t cp;
        unsigned char c = (unsigned char)u8[i++];
        if (c < 0x80) {
            cp = c;
        } else if ((c >> 5) == 6 && i < u8.size()) {
            cp = ((c & 0x1F) << 6) | ((unsigned char)u8[i++] & 0x3F);
        } else if ((c >> 4) == 14 && i + 1 < u8.size()) {
            unsigned char b1 = (unsigned char)u8[i++];
            unsigned char b2 = (unsigned char)u8[i++];
            cp = ((c & 0x0F) << 12) | ((b1 & 0x3F) << 6) | (b2 & 0x3F);
        } else if ((c >> 3) == 30 && i + 2 < u8.size()) {
            unsigned char b1 = (unsigned char)u8[i++];
            unsigned char b2 = (unsigned char)u8[i++];
            unsigned char b3 = (unsigned char)u8[i++];
            cp = ((c & 0x07) << 18) | ((b1 & 0x3F) << 12) | ((b2 & 0x3F) << 6) | (b3 & 0x3F);
        } else {
            continue;
        }
        if (cp < 0x10000) {
            out[out_idx++] = (uint16_t)cp;
        } else if (out_idx < max_chars - 2) {
            cp -= 0x10000;
            out[out_idx++] = (uint16_t)(0xD800 + (cp >> 10));
            out[out_idx++] = (uint16_t)(0xDC00 + (cp & 0x3FF));
        } else {
            break;
        }
    }
    out[out_idx] = 0;
}

static std::string utf16_to_utf8_n(const uint16_t* u16, size_t max_units) {
    if (!u16 || max_units == 0) return "";
    std::vector<uint16_t> tmp(max_units + 1, 0);
    for (size_t i = 0; i < max_units; ++i) {
        tmp[i] = u16[i];
    }
    return utf16_to_utf8(tmp.data());
}

static void utf8_to_utf16_vec(const std::string& u8, std::vector<uint16_t>& out) {
    out.clear();
    size_t i = 0;
    while (i < u8.size()) {
        uint32_t cp;
        unsigned char c = (unsigned char)u8[i++];
        if (c < 0x80) {
            cp = c;
        } else if ((c >> 5) == 6 && i < u8.size()) {
            cp = ((c & 0x1F) << 6) | ((unsigned char)u8[i++] & 0x3F);
        } else if ((c >> 4) == 14 && i + 1 < u8.size()) {
            unsigned char b1 = (unsigned char)u8[i++];
            unsigned char b2 = (unsigned char)u8[i++];
            cp = ((c & 0x0F) << 12) | ((b1 & 0x3F) << 6) | (b2 & 0x3F);
        } else if ((c >> 3) == 30 && i + 2 < u8.size()) {
            unsigned char b1 = (unsigned char)u8[i++];
            unsigned char b2 = (unsigned char)u8[i++];
            unsigned char b3 = (unsigned char)u8[i++];
            cp = ((c & 0x07) << 18) | ((b1 & 0x3F) << 12) | ((b2 & 0x3F) << 6) | (b3 & 0x3F);
        } else {
            cp = '?';
        }
        if (cp <= 0xFFFF) {
            out.push_back((uint16_t)cp);
        } else {
            cp -= 0x10000;
            out.push_back((uint16_t)(0xD800 + (cp >> 10)));
            out.push_back((uint16_t)(0xDC00 + (cp & 0x3FF)));
        }
    }
}

static std::string win32_to_posix_path_str(std::string path) {
    for (char& c : path) {
        if (c == '\\') c = '/';
    }
    bool was_absolute = false;
    if (path.rfind("//?/UNC/", 0) == 0) {
        path = "//" + path.substr(8);
        was_absolute = true;
    } else if (path.rfind("//?/", 0) == 0) {
        path = path.substr(4);
        was_absolute = true;
    } else if (path.rfind("/??/", 0) == 0) {
        path = path.substr(4);
        was_absolute = true;
    } else if (path.rfind("/??/", 0) == 0) {
        path = path.substr(4);
        was_absolute = true;
    }
    if (path.size() >= 2 && path[1] == ':' && ((path[0] >= 'a' && path[0] <= 'z') || (path[0] >= 'A' && path[0] <= 'Z'))) {
        path = path.substr(2);
        was_absolute = true;
    }
    if (!path.empty() && path[0] == '/') {
        was_absolute = true;
    }
    std::string cleaned;
    for (size_t i = 0; i < path.size(); ++i) {
        if (path[i] == '/' && !cleaned.empty() && cleaned.back() == '/') {
            continue;
        }
        cleaned.push_back(path[i]);
    }
    if (was_absolute && (cleaned.empty() || cleaned[0] != '/')) {
        cleaned = "/" + cleaned;
    }
    return cleaned;
}

static std::string win32_to_posix_path(const uint16_t* u16) {
    if (!u16) return "";
    std::string path = utf16_to_utf8(u16);
    for (char& c : path) {
        if (c == '\\') c = '/';
    }
    bool was_absolute = false;
    if (path.rfind("//?/UNC/", 0) == 0) {
        path = "//" + path.substr(8);
        was_absolute = true;
    } else if (path.rfind("//?/", 0) == 0) {
        path = path.substr(4);
        was_absolute = true;
    }
    if (path.size() >= 2 && path[1] == ':' && ((path[0] >= 'a' && path[0] <= 'z') || (path[0] >= 'A' && path[0] <= 'Z'))) {
        path = path.substr(2);
        was_absolute = true;
    }
    if (!path.empty() && path[0] == '/') {
        was_absolute = true;
    }
    std::string cleaned;
    for (size_t i = 0; i < path.size(); ++i) {
        if (path[i] == '/' && !cleaned.empty() && cleaned.back() == '/') {
            continue;
        }
        cleaned.push_back(path[i]);
    }
    if (was_absolute && (cleaned.empty() || cleaned[0] != '/')) {
        cleaned = "/" + cleaned;
    }
    return cleaned;
}

static void posix_time_to_filetime(time_t sec, long nsec, uint32_t* dwLow, uint32_t* dwHigh) {
    uint64_t ft = ((uint64_t)sec + 11644473600ULL) * 10000000ULL + (nsec / 100);
    if (dwLow) *dwLow = (uint32_t)(ft & 0xFFFFFFFF);
    if (dwHigh) *dwHigh = (uint32_t)(ft >> 32);
}

static void fill_attribute_data(const struct stat& st, Win32FileAttributeData* data) {
    if (!data) return;
    memset(data, 0, sizeof(*data));
    if (S_ISDIR(st.st_mode)) {
        data->dwFileAttributes = 0x10; // FILE_ATTRIBUTE_DIRECTORY
    } else {
        data->dwFileAttributes = 0x80; // FILE_ATTRIBUTE_NORMAL
    }
    if ((st.st_mode & S_IWUSR) == 0) {
        data->dwFileAttributes |= 0x01; // FILE_ATTRIBUTE_READONLY
    }
    data->nFileSizeHigh = (uint32_t)((uint64_t)st.st_size >> 32);
    data->nFileSizeLow = (uint32_t)((uint64_t)st.st_size & 0xFFFFFFFF);
#if defined(__APPLE__)
    posix_time_to_filetime(st.st_ctimespec.tv_sec, st.st_ctimespec.tv_nsec, &data->ftCreationTime_low, &data->ftCreationTime_high);
    posix_time_to_filetime(st.st_atimespec.tv_sec, st.st_atimespec.tv_nsec, &data->ftLastAccessTime_low, &data->ftLastAccessTime_high);
    posix_time_to_filetime(st.st_mtimespec.tv_sec, st.st_mtimespec.tv_nsec, &data->ftLastWriteTime_low, &data->ftLastWriteTime_high);
#else
    posix_time_to_filetime(st.st_ctime, 0, &data->ftCreationTime_low, &data->ftCreationTime_high);
    posix_time_to_filetime(st.st_atime, 0, &data->ftLastAccessTime_low, &data->ftLastAccessTime_high);
    posix_time_to_filetime(st.st_mtime, 0, &data->ftLastWriteTime_low, &data->ftLastWriteTime_high);
#endif
}

static void ensure_parent_dirs(const std::string& path) {
    size_t pos = path.find_last_of('/');
    if (pos == std::string::npos || pos == 0) return;
    std::string dir = path.substr(0, pos);
    char tmp[1024];
    snprintf(tmp, sizeof(tmp), "%s", dir.c_str());
    size_t len = strlen(tmp);
    for (size_t i = 1; i < len; ++i) {
        if (tmp[i] == '/') {
            tmp[i] = '\0';
            mkdir(tmp, 0755);
            tmp[i] = '/';
        }
    }
    mkdir(tmp, 0755);
}

struct FindFileContext {
    DIR* dir;
    std::string dir_path;
    std::string pattern;
};

struct NtUnicodeString {
    uint16_t Length;
    uint16_t MaximumLength;
    intptr_t Buffer;
};

struct NtObjectAttributes {
    uint32_t Length;
    intptr_t RootDirectory;
    NtUnicodeString* ObjectName;
    uint32_t Attributes;
    void* SecurityDescriptor;
    void* SecurityQualityOfService;
};

struct NtIoStatusBlock {
    intptr_t Status;
    intptr_t Information;
};

#pragma pack(push, 4)
struct NtFileFullDirInformation {
    uint32_t NextEntryOffset;
    uint32_t FileIndex;
    int64_t CreationTime;
    int64_t LastAccessTime;
    int64_t LastWriteTime;
    int64_t ChangeTime;
    int64_t EndOfFile;
    int64_t AllocationSize;
    int32_t FileAttributes;
    uint32_t FileNameLength;
    uint32_t EaSize;
    uint16_t FileName[1];
};
#pragma pack(pop)
static_assert(offsetof(NtFileFullDirInformation, FileName) == 68, "NtFileFullDirInformation FileName offset mismatch");

static std::unordered_map<intptr_t, FindFileContext*> s_find_handles;
static intptr_t s_next_find_handle = 100000;
static pthread_mutex_t s_find_mutex = PTHREAD_MUTEX_INITIALIZER;

extern "C" {


// 1. SetThreadErrorMode
int32_t SetThreadErrorMode(uint32_t dwNewMode, uint32_t* lpOldMode) {
    if (lpOldMode) *lpOldMode = 0;
    return 1;
}

// 2. GetFileAttributesExW
int32_t GetFileAttributesExW(const uint16_t* lpFileName, uint32_t fInfoLevelId, void* lpFileInformation) {
    std::string path = win32_to_posix_path(lpFileName);
    if (path.empty()) {
        set_win32_last_error(2);
        return 0;
    }
    struct stat st;
    if (stat(path.c_str(), &st) != 0) {
        set_win32_last_error(posix_to_win32_error(errno));
        return 0;
    }
    fill_attribute_data(st, (Win32FileAttributeData*)lpFileInformation);
    set_win32_last_error(0);
    return 1;
}

// 3. CreateFileW
intptr_t CreateFileW(const uint16_t* lpFileName, int32_t dwDesiredAccess, int32_t dwShareMode, void* lpSecurityAttributes, int32_t dwCreationDisposition, int32_t dwFlagsAndAttributes, intptr_t hTemplateFile) {
    std::string path = win32_to_posix_path(lpFileName);
    if (path.empty()) {
        set_win32_last_error(2);
        return (intptr_t)-1;
    }

    int flags = 0;
    uint32_t access = (uint32_t)dwDesiredAccess;
    bool is_read = (access & 0x80000000) != 0;
    bool is_write = (access & 0x40000000) != 0;
    if (is_read && is_write) flags |= O_RDWR;
    else if (is_write) flags |= O_WRONLY;
    else flags |= O_RDONLY;

    if (dwCreationDisposition == 1) { // CREATE_NEW
        flags |= O_CREAT | O_EXCL;
    } else if (dwCreationDisposition == 2) { // CREATE_ALWAYS
        flags |= O_CREAT | O_TRUNC;
    } else if (dwCreationDisposition == 4) { // OPEN_ALWAYS
        flags |= O_CREAT;
    } else if (dwCreationDisposition == 5) { // TRUNCATE_EXISTING
        flags |= O_TRUNC;
    }

    if (dwCreationDisposition == 3 || dwCreationDisposition == 4) {
        struct stat st;
        if (stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) {
            DIR* d = opendir(path.c_str());
            if (!d) {
                set_win32_last_error(posix_to_win32_error(errno));
                return (intptr_t)-1;
            }
            FindFileContext* ctx = new FindFileContext();
            ctx->dir = d;
            ctx->dir_path = path;
            ctx->pattern = "*";
            pthread_mutex_lock(&s_find_mutex);
            intptr_t handle = ++s_next_find_handle;
            s_find_handles[handle] = ctx;
            pthread_mutex_unlock(&s_find_mutex);
            set_win32_last_error(0);
            return handle;
        }
    }

    if (flags & O_CREAT) {
        ensure_parent_dirs(path);
    }

    int fd = open(path.c_str(), flags, 0666);
    if (fd < 0) {
        set_win32_last_error(posix_to_win32_error(errno));
        return (intptr_t)-1;
    }
    set_win32_last_error(0);
    return (intptr_t)fd;
}

// 4. CreateFile (ANSI)
int32_t CreateFile(char* lpFileName, uint32_t dwDesiredAccess, uint32_t dwShareMode, uint32_t dwSecurityAttributes, uint32_t dwCreationDisposition, uint32_t dwFlagsAndAttributes, uint32_t hTemplateFile) {
    if (!lpFileName) {
        set_win32_last_error(2);
        return -1;
    }
    int flags = 0;
    if ((dwDesiredAccess & 0xC0000000) == 0xC0000000) flags |= O_RDWR;
    else if (dwDesiredAccess & 0x40000000) flags |= O_WRONLY;
    else flags |= O_RDONLY;
    if (dwCreationDisposition == 1) flags |= O_CREAT | O_EXCL;
    else if (dwCreationDisposition == 2) flags |= O_CREAT | O_TRUNC;
    else if (dwCreationDisposition == 4) flags |= O_CREAT;
    else if (dwCreationDisposition == 5) flags |= O_TRUNC;
    if (flags & O_CREAT) ensure_parent_dirs(lpFileName);
    int fd = open(lpFileName, flags, 0666);
    if (fd < 0) {
        set_win32_last_error(posix_to_win32_error(errno));
        return -1;
    }
    set_win32_last_error(0);
    return fd;
}

// 5. CloseHandle
int32_t CloseHandle(intptr_t hObject) {
    if (hObject == (intptr_t)-1 || hObject <= 0) {
        set_win32_last_error(6); // ERROR_INVALID_HANDLE
        return 0;
    }
    // Check if it's a directory find handle
    pthread_mutex_lock(&s_find_mutex);
    auto it = s_find_handles.find(hObject);
    if (it != s_find_handles.end()) {
        if (it->second->dir) closedir(it->second->dir);
        delete it->second;
        s_find_handles.erase(it);
        pthread_mutex_unlock(&s_find_mutex);
        set_win32_last_error(0);
        return 1;
    }
    pthread_mutex_unlock(&s_find_mutex);

    if (hObject >= 3) {
        close((int)hObject);
    }
    set_win32_last_error(0);
    return 1;
}

// 6. ReadFile
int32_t ReadFile(intptr_t hFile, uint8_t* lpBuffer, int32_t nNumberOfBytesToRead, int32_t* lpNumberOfBytesRead, intptr_t lpOverlapped) {
    if (hFile < 0) {
        set_win32_last_error(6);
        return 0;
    }
    ssize_t n = read((int)hFile, lpBuffer, (size_t)nNumberOfBytesToRead);
    if (n < 0) {
        if (lpNumberOfBytesRead) *lpNumberOfBytesRead = 0;
        set_win32_last_error(posix_to_win32_error(errno));
        return 0;
    }
    if (lpNumberOfBytesRead) *lpNumberOfBytesRead = (int32_t)n;
    set_win32_last_error(0);
    return 1;
}

// 7. WriteFile
int32_t WriteFile(intptr_t hFile, uint8_t* lpBuffer, int32_t nNumberOfBytesToWrite, int32_t* lpNumberOfBytesWritten, intptr_t lpOverlapped) {
    if (hFile < 0) {
        set_win32_last_error(6);
        return 0;
    }
    ssize_t n = write((int)hFile, lpBuffer, (size_t)nNumberOfBytesToWrite);
    if (n < 0) {
        if (lpNumberOfBytesWritten) *lpNumberOfBytesWritten = 0;
        set_win32_last_error(posix_to_win32_error(errno));
        return 0;
    }
    if (lpNumberOfBytesWritten) *lpNumberOfBytesWritten = (int32_t)n;
    set_win32_last_error(0);
    return 1;
}

// 8. FlushFileBuffers
int32_t FlushFileBuffers(void* hFile) {
    intptr_t fd = (intptr_t)hFile;
    if (fd >= 0) fsync((int)fd);
    set_win32_last_error(0);
    return 1;
}

// 9. DeleteFileW
int32_t DeleteFileW(const uint16_t* lpFileName) {
    std::string path = win32_to_posix_path(lpFileName);
    if (path.empty()) {
        set_win32_last_error(2);
        return 0;
    }
    if (unlink(path.c_str()) != 0) {
        set_win32_last_error(posix_to_win32_error(errno));
        return 0;
    }
    set_win32_last_error(0);
    return 1;
}

// 10. CreateDirectoryW
int32_t CreateDirectoryW(const uint16_t* lpPathName, void* lpSecurityAttributes) {
    std::string path = win32_to_posix_path(lpPathName);
    if (path.empty()) {
        set_win32_last_error(3);
        return 0;
    }
    ensure_parent_dirs(path);
    if (mkdir(path.c_str(), 0755) != 0) {
        set_win32_last_error(posix_to_win32_error(errno));
        return 0;
    }
    set_win32_last_error(0);
    return 1;
}

// 11. RemoveDirectoryW
int32_t RemoveDirectoryW(const uint16_t* lpPathName) {
    std::string path = win32_to_posix_path(lpPathName);
    if (path.empty()) {
        set_win32_last_error(3);
        return 0;
    }
    if (rmdir(path.c_str()) != 0) {
        set_win32_last_error(posix_to_win32_error(errno));
        return 0;
    }
    set_win32_last_error(0);
    return 1;
}

// 12. MoveFileExW
int32_t MoveFileExW(const uint16_t* lpExistingFileName, const uint16_t* lpNewFileName, uint32_t dwFlags) {
    std::string src = win32_to_posix_path(lpExistingFileName);
    std::string dst = win32_to_posix_path(lpNewFileName);
    if (src.empty() || dst.empty()) {
        set_win32_last_error(2);
        return 0;
    }
    ensure_parent_dirs(dst);
    if (rename(src.c_str(), dst.c_str()) != 0) {
        set_win32_last_error(posix_to_win32_error(errno));
        return 0;
    }
    set_win32_last_error(0);
    return 1;
}

// 13. ReplaceFileW
int32_t ReplaceFileW(const uint16_t* lpReplacedFileName, const uint16_t* lpReplacementFileName, const uint16_t* lpBackupFileName, int32_t dwReplaceFlags, intptr_t lpExclude, intptr_t lpReserved) {
    std::string rep = win32_to_posix_path(lpReplacedFileName);
    std::string with = win32_to_posix_path(lpReplacementFileName);
    if (lpBackupFileName) {
        std::string bak = win32_to_posix_path(lpBackupFileName);
        if (!bak.empty()) rename(rep.c_str(), bak.c_str());
    }
    if (rename(with.c_str(), rep.c_str()) != 0) {
        set_win32_last_error(posix_to_win32_error(errno));
        return 0;
    }
    set_win32_last_error(0);
    return 1;
}

// 14. CopyFileExW
int32_t CopyFileExW(const uint16_t* lpExistingFileName, const uint16_t* lpNewFileName, intptr_t lpProgressRoutine, intptr_t lpData, int32_t* pbCancel, int32_t dwCopyFlags) {
    std::string src = win32_to_posix_path(lpExistingFileName);
    std::string dst = win32_to_posix_path(lpNewFileName);
    int in_fd = open(src.c_str(), O_RDONLY);
    if (in_fd < 0) {
        set_win32_last_error(posix_to_win32_error(errno));
        return 0;
    }
    ensure_parent_dirs(dst);
    int out_fd = open(dst.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (out_fd < 0) {
        close(in_fd);
        set_win32_last_error(posix_to_win32_error(errno));
        return 0;
    }
    char buf[8192];
    ssize_t n;
    while ((n = read(in_fd, buf, sizeof(buf))) > 0) {
        if (write(out_fd, buf, n) != n) {
            close(in_fd); close(out_fd);
            set_win32_last_error(posix_to_win32_error(errno));
            return 0;
        }
    }
    close(in_fd);
    close(out_fd);
    set_win32_last_error(0);
    return 1;
}

// 15. GetFullPathName
int32_t GetFullPathName(const uint16_t* lpFileName, int32_t nBufferLength, const uint16_t* lpBuffer, intptr_t* lpFilePart) {
    std::string path = win32_to_posix_path(lpFileName);
    if (path.empty()) {
        set_win32_last_error(2);
        return 0;
    }
    char resolved[PATH_MAX];
    const char* p = realpath(path.c_str(), resolved);
    std::string full = p ? p : path;
    if (lpBuffer && nBufferLength > 0) {
        utf8_to_utf16(full, (uint16_t*)lpBuffer, nBufferLength);
    }
    if (lpFilePart) *lpFilePart = 0;
    return (int32_t)full.size();
}

// 16. FindFirstFileExW
void* FindFirstFileExW(const uint16_t* lpFileName, int32_t fInfoLevelId, void* lpFindFileData, int32_t fSearchOp, void* lpSearchFilter, int32_t dwAdditionalFlags) {
    std::string path = win32_to_posix_path(lpFileName);
    std::string dir_path = ".";
    std::string pattern = "*";
    
    struct stat st_check;
    if (stat(path.c_str(), &st_check) == 0 && S_ISDIR(st_check.st_mode)) {
        dir_path = path;
        pattern = "*";
    } else {
        size_t last_slash = path.find_last_of('/');
        if (last_slash != std::string::npos) {
            dir_path = path.substr(0, last_slash);
            pattern = path.substr(last_slash + 1);
            if (dir_path.empty()) dir_path = "/";
        } else {
            pattern = path;
        }
    }
    DIR* d = opendir(dir_path.c_str());
    if (!d) {
        set_win32_last_error(posix_to_win32_error(errno));
        return (void*)(intptr_t)-1;
    }
    struct dirent* de = readdir(d);
    while (de) {
        if (strcmp(de->d_name, ".") != 0 && strcmp(de->d_name, "..") != 0) {
            if (pattern == "*" || pattern == "*.*" || fnmatch(pattern.c_str(), de->d_name, 0) == 0) {
                break;
            }
        }
        de = readdir(d);
    }
    if (!de) {
        closedir(d);
        set_win32_last_error(18); // ERROR_NO_MORE_FILES
        return (void*)(intptr_t)-1;
    }
    if (lpFindFileData) {
        Win32FindData* fd = (Win32FindData*)lpFindFileData;
        memset(fd, 0, sizeof(*fd));
        utf8_to_utf16(de->d_name, fd->cFileName, 260);
        std::string full = dir_path + "/" + de->d_name;
        struct stat st;
        if (stat(full.c_str(), &st) == 0) {
            fd->dwFileAttributes = S_ISDIR(st.st_mode) ? 0x10 : 0x80;
            fd->nFileSizeHigh = (uint32_t)((uint64_t)st.st_size >> 32);
            fd->nFileSizeLow = (uint32_t)((uint64_t)st.st_size & 0xFFFFFFFF);
        } else {
            fd->dwFileAttributes = 0x80;
        }
    }
    pthread_mutex_lock(&s_find_mutex);
    intptr_t handle = ++s_next_find_handle;
    FindFileContext* ctx = new FindFileContext();
    ctx->dir = d;
    ctx->dir_path = dir_path;
    ctx->pattern = pattern;
    s_find_handles[handle] = ctx;
    pthread_mutex_unlock(&s_find_mutex);
    set_win32_last_error(0);
    return (void*)handle;
}

// 17. FindNextFileW
int32_t FindNextFileW(void* hFindFile, void* lpFindFileData) {
    pthread_mutex_lock(&s_find_mutex);
    auto it = s_find_handles.find((intptr_t)hFindFile);
    if (it == s_find_handles.end() || !it->second->dir) {
        pthread_mutex_unlock(&s_find_mutex);
        set_win32_last_error(6); // ERROR_INVALID_HANDLE
        return 0;
    }
    FindFileContext* ctx = it->second;
    std::string dir_path = ctx->dir_path;
    std::string pattern = ctx->pattern;
    DIR* d = ctx->dir;
    pthread_mutex_unlock(&s_find_mutex);

    struct dirent* de = readdir(d);
    while (de) {
        if (strcmp(de->d_name, ".") != 0 && strcmp(de->d_name, "..") != 0) {
            if (pattern == "*" || pattern == "*.*" || fnmatch(pattern.c_str(), de->d_name, 0) == 0) {
                break;
            }
        }
        de = readdir(d);
    }
    if (!de) {
        set_win32_last_error(18); // ERROR_NO_MORE_FILES
        return 0;
    }
    if (lpFindFileData) {
        Win32FindData* fd = (Win32FindData*)lpFindFileData;
        memset(fd, 0, sizeof(*fd));
        utf8_to_utf16(de->d_name, fd->cFileName, 260);
        std::string full = dir_path + "/" + de->d_name;
        struct stat st;
        if (stat(full.c_str(), &st) == 0) {
            fd->dwFileAttributes = S_ISDIR(st.st_mode) ? 0x10 : 0x80;
            fd->nFileSizeHigh = (uint32_t)((uint64_t)st.st_size >> 32);
            fd->nFileSizeLow = (uint32_t)((uint64_t)st.st_size & 0xFFFFFFFF);
        } else {
            fd->dwFileAttributes = 0x80;
        }
    }
    set_win32_last_error(0);
    return 1;
}

// 18. SetFileAttributesW
int32_t SetFileAttributesW(const uint16_t* lpFileName, int32_t dwFileAttributes) {
    set_win32_last_error(0);
    return 1;
}

// 19. SetFileInformationByHandle
int32_t SetFileInformationByHandle(void* hFile, uint32_t FileInformationClass, void* lpFileInformation, uint32_t dwBufferSize) {
    set_win32_last_error(0);
    return 1;
}

// 20. GetFileType
int32_t GetFileType(void* hFile) {
    intptr_t fd = (intptr_t)hFile;
    struct stat st;
    if (fstat((int)fd, &st) == 0) {
        if (S_ISREG(st.st_mode)) return 1; // FILE_TYPE_DISK
        if (S_ISCHR(st.st_mode)) return 2; // FILE_TYPE_CHAR
        if (S_ISFIFO(st.st_mode)) return 3; // FILE_TYPE_PIPE
    }
    return 1;
}

// 21. GetStdHandle
intptr_t GetStdHandle(int32_t nStdHandle) {
    if (nStdHandle == -10) return 0; // STD_INPUT_HANDLE
    if (nStdHandle == -11) return 1; // STD_OUTPUT_HANDLE
    if (nStdHandle == -12) return 2; // STD_ERROR_HANDLE
    return (intptr_t)-1;
}

// 22. DuplicateHandle
int32_t DuplicateHandle(intptr_t hSourceProcessHandle, void* hSourceHandle, intptr_t hTargetProcessHandle, void** lpTargetHandle, uint32_t dwDesiredAccess, int32_t bInheritHandle, uint32_t dwOptions) {
    int fd = dup((int)(intptr_t)hSourceHandle);
    if (lpTargetHandle) *lpTargetHandle = (void*)(intptr_t)fd;
    return fd >= 0 ? 1 : 0;
}

// 23. CreatePipe
int32_t CreatePipe(void** hReadPipe, void** hWritePipe, void* lpPipeAttributes, int32_t nSize) {
    int fds[2];
    if (pipe(fds) == 0) {
        if (hReadPipe) *hReadPipe = (void*)(intptr_t)fds[0];
        if (hWritePipe) *hWritePipe = (void*)(intptr_t)fds[1];
        set_win32_last_error(0);
        return 1;
    }
    set_win32_last_error(posix_to_win32_error(errno));
    return 0;
}

// 24. RtlMoveMemory
void RtlMoveMemory(void* Destination, void* Source, int32_t Length) {
    if (Destination && Source && Length > 0) {
        memmove(Destination, Source, (size_t)Length);
    }
}

// 25. GetProcessHeap
intptr_t GetProcessHeap() {
    return (intptr_t)1;
}

// 26. HeapAlloc
void* HeapAlloc(void* hHeap, uint32_t dwFlags, intptr_t dwBytes) {
    if (dwFlags & 8) return calloc(1, (size_t)dwBytes);
    return malloc((size_t)dwBytes);
}

// 27. HeapFree
int32_t HeapFree(void* hHeap, uint32_t dwFlags, void* lpMem) {
    if (lpMem) free(lpMem);
    return 1;
}

// 28. LocalFree
intptr_t LocalFree(intptr_t hMem) {
    if (hMem) free((void*)hMem);
    return 0;
}

// 29. GlobalAlloc
void* GlobalAlloc(uint32_t uFlags, intptr_t dwBytes) {
    return (uFlags & 0x0040) ? calloc(1, (size_t)dwBytes) : malloc((size_t)dwBytes);
}

// 30. GlobalFree
void* GlobalFree(void* hMem) {
    if (hMem) free(hMem);
    return NULL;
}

// 31. GlobalLock
void* GlobalLock(void* hMem) {
    return hMem;
}

// 32. GlobalUnlock
int32_t GlobalUnlock(void* hMem) {
    return 0;
}

// 33. BCryptGenRandom
uint32_t BCryptGenRandom(intptr_t hAlgorithm, uint8_t* pbBuffer, int32_t cbBuffer, int32_t dwFlags) {
    if (pbBuffer && cbBuffer > 0) {
        arc4random_buf(pbBuffer, (size_t)cbBuffer);
    }
    return 0; // STATUS_SUCCESS
}

// 34. QueryPerformanceCounter
int32_t QueryPerformanceCounter(int64_t* lpPerformanceCount) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    if (lpPerformanceCount) {
        *lpPerformanceCount = (int64_t)ts.tv_sec * 1000000000LL + ts.tv_nsec;
    }
    return 1;
}

// 35. GetSystemTimeAsFileTime
void GetSystemTimeAsFileTime(void* lpSystemTimeAsFileTime) {
    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    uint32_t low = 0, high = 0;
    posix_time_to_filetime(ts.tv_sec, ts.tv_nsec, &low, &high);
    uint32_t* p = (uint32_t*)lpSystemTimeAsFileTime;
    if (p) {
        p[0] = low;
        p[1] = high;
    }
}

// 36. GetDynamicTimeZoneInformation
uint32_t GetDynamicTimeZoneInformation(void* pTimeZoneInformation) {
    if (pTimeZoneInformation) memset(pTimeZoneInformation, 0, 432);
    return 2; // TIME_ZONE_ID_UNKNOWN
}

// 37. GetTimeZoneInformation
uint32_t GetTimeZoneInformation(void* lpTimeZoneInformation) {
    if (lpTimeZoneInformation) memset(lpTimeZoneInformation, 0, 172);
    return 2; // TIME_ZONE_ID_UNKNOWN
}

// 38. OutputDebugString
void OutputDebugString(void* lpOutputString) {
    if (lpOutputString) {
        fprintf(stderr, "[Win32 Debug] %s\n", (const char*)lpOutputString);
    }
}

// 39. GetComputerNameEx
int32_t GetComputerNameEx(int32_t NameType, char* lpBuffer, int32_t* nSize) {
    if (lpBuffer && nSize && *nSize > 0) {
        gethostname(lpBuffer, (size_t)*nSize);
        *nSize = (int32_t)strlen(lpBuffer);
        return 1;
    }
    return 0;
}

// 40. MultiByteToWideChar
int32_t MultiByteToWideChar(uint32_t CodePage, uint32_t dwFlags, uint8_t* lpMultiByteStr, int32_t cbMultiByte, uint16_t* lpWideCharStr, int32_t cchWideChar) {
    if (!lpMultiByteStr) return 0;
    std::string s = cbMultiByte > 0 ? std::string((char*)lpMultiByteStr, cbMultiByte) : std::string((char*)lpMultiByteStr);
    if (!lpWideCharStr || cchWideChar == 0) {
        return (int32_t)s.size();
    }
    utf8_to_utf16(s, lpWideCharStr, cchWideChar);
    return (int32_t)s.size();
}

// 41. FormatMessage
int32_t FormatMessage(int32_t dwFlags, intptr_t lpSource, uint32_t dwMessageId, int32_t dwLanguageId, void* lpBuffer, int32_t nSize, void* Arguments) {
    return 0;
}

// 42. FormatMessageW
int32_t FormatMessageW(int32_t dwFlags, intptr_t lpSource, uint32_t dwMessageId, int32_t dwLanguageId, const uint16_t* lpBuffer, int32_t nSize, intptr_t* Arguments) {
    return 0;
}

// 43. GetLogicalDrives
int32_t GetLogicalDrives() {
    return 4; // Drive C:
}

// 44. GetFileMUIPath
int32_t GetFileMUIPath(uint32_t dwFlags, const uint16_t* pcwszFilePath, const uint16_t* pwszLanguage, int32_t* pcchLanguage, const uint16_t* pwszFileMUIPath, int32_t* pcchFileMUIPath, int64_t* pululEnumerator) {
    return 0;
}

// 45. GetCurrentPackageId
int32_t GetCurrentPackageId(int32_t* bufferLength, uint8_t* buffer) {
    return 15700; // APPMODEL_ERROR_NO_PACKAGE
}

// 46. GetSystemDefaultLCID
int32_t GetSystemDefaultLCID() {
    return 1033; // en-US
}

// 47. IsDebuggerPresent
int32_t IsDebuggerPresent() {
    return 0;
}

// 48. DebugBreak
void DebugBreak() {
}

// 49. GetCurrentProcess
intptr_t GetCurrentProcess() {
    return (intptr_t)-1;
}

// 50. GetModuleHandle
intptr_t GetModuleHandle(const uint16_t* lpModuleName) {
    return (intptr_t)1;
}

// 51. GetModuleFileName
uint32_t GetModuleFileName(intptr_t hModule, char* lpFilename, int32_t nSize) {
    if (lpFilename && nSize > 0) {
        snprintf(lpFilename, (size_t)nSize, "CasualtiesUnknown");
        return (uint32_t)strlen(lpFilename);
    }
    return 0;
}

// 52. FreeLibrary
int32_t FreeLibrary(intptr_t hLibModule) {
    return 1;
}

// 53. LoadLibraryEx
void* LoadLibraryEx(char* lpLibFileName, intptr_t hFile, uint32_t dwFlags) {
    set_win32_last_error(126); // ERROR_MOD_NOT_FOUND
    return NULL;
}

// 54. LoadLibraryExW
void* LoadLibraryExW(const uint16_t* lpLibFileName, intptr_t hFile, int32_t dwFlags) {
    set_win32_last_error(126);
    return NULL;
}

// 55. GetProcAddress
intptr_t GetProcAddress(intptr_t hModule, char* lpProcName) {
    set_win32_last_error(127); // ERROR_PROC_NOT_FOUND
    return 0;
}

// 56. Beep
void Beep(int32_t dwFreq, int32_t dwDuration) {
}

// Stub for [kernel32] CancelIoEx
int32_t CancelIoEx(void* a0, void* a1) { return 0; }

// Stub for [api_ms_win_core_threadpool_l1_2_0] CancelThreadpoolIo
void CancelThreadpoolIo(void* a0) { }

// Stub for [crypt32] CertFreeCertificateContext
int32_t CertFreeCertificateContext(intptr_t a0) { return 0; }

// Stub for [crypt32] CertVerifyCertificateChainPolicy
int32_t CertVerifyCertificateChainPolicy(intptr_t a0, void* a1, void* a2, void* a3) { return 0; }

// Stub for [kernel32] ClearCommError
int32_t ClearCommError(int32_t a0, uint32_t* a1, void* a2) { return 0; }

// Stub for [advapi32] ClearEventLog
int32_t ClearEventLog(intptr_t a0, char* a1) { return 0; }

// Stub for [advapi32] CloseEventLog
int32_t CloseEventLog(intptr_t a0) { return 0; }

// Stub for [api_ms_win_core_threadpool_l1_2_0] CloseThreadpoolIo
void CloseThreadpoolIo(intptr_t a0) { }

// Stub for [ole32] CoCreateInstance
int32_t CoCreateInstance(void* a0, intptr_t a1, uint32_t a2, void* a3, intptr_t* a4) { return -2147467262; }

// Stub for [kernel32] ConnectNamedPipe
int32_t ConnectNamedPipe(void* a0, void* a1) { return 0; }

// Stub for [user32] CopyImage
intptr_t CopyImage(void* a0, int32_t a1, int32_t a2, int32_t a3, int32_t a4) { return 0; }

// Stub for [user32] CreateIconFromResourceEx
intptr_t CreateIconFromResourceEx(uint8_t* a0, int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6) { return 0; }

// Stub for [user32] CreateIconIndirect
intptr_t CreateIconIndirect(void* a0) { return 0; }

// Stub for [kernel32] CreateNamedPipeW
void* CreateNamedPipeW(const uint16_t* a0, int32_t a1, int32_t a2, int32_t a3, int32_t a4, int32_t a5, int32_t a6, void* a7) { return NULL; }

// Stub for [api_ms_win_core_threadpool_l1_2_0] CreateThreadpoolIo
void* CreateThreadpoolIo(void* a0, intptr_t a1, intptr_t a2, intptr_t a3) { return NULL; }

// Stub for [kernel32] CreateWaitableTimer
void* CreateWaitableTimer(intptr_t a0, int32_t a1, const uint16_t* a2) { return NULL; }

// Stub for [crypt32] CryptFindOIDInfo
intptr_t CryptFindOIDInfo(int32_t a0, intptr_t a1, int32_t a2) { return 0; }

// Stub for [crypt32] CryptProtectData
int32_t CryptProtectData(void* a0, const uint16_t* a1, void* a2, intptr_t a3, intptr_t a4, int32_t a5, void* a6) { return 0; }

// Stub for [crypt32] CryptProtectMemory
int32_t CryptProtectMemory(uint8_t* a0, uint32_t a1, uint32_t a2) { return 0; }

// Stub for [crypt32] CryptUnprotectData
int32_t CryptUnprotectData(void* a0, intptr_t a1, void* a2, intptr_t a3, intptr_t a4, int32_t a5, void* a6) { return 0; }

// Stub for [crypt32] CryptUnprotectMemory
int32_t CryptUnprotectMemory(uint8_t* a0, uint32_t a1, uint32_t a2) { return 0; }

// Stub for [kernel32] DeleteVolumeMountPointW
int32_t DeleteVolumeMountPointW(const uint16_t* a0) { return 0; }

// Stub for [advapi32] DeregisterEventSource
int32_t DeregisterEventSource(intptr_t a0) { return 0; }

// Stub for [user32] DestroyIcon
int32_t DestroyIcon(void* a0) { return 1; }

// Stub for [kernel32] DisconnectNamedPipe
int32_t DisconnectNamedPipe(void* a0) { return 0; }

// Stub for [user32] DrawIconEx
int32_t DrawIconEx(void* a0, int32_t a1, int32_t a2, void* a3, int32_t a4, int32_t a5, int32_t a6, void* a7, int32_t a8) { return 0; }

// Stub for [api_ms_win_core_timezone_l1_1_0] EnumDynamicTimeZoneInformation
uint32_t EnumDynamicTimeZoneInformation(uint32_t a0, void* a1) { return 0; }

// Stub for [kernel32] EscapeCommFunction
int32_t EscapeCommFunction(int32_t a0, uint32_t a1) { return 0; }

// Stub for [advapi32] EventActivityIdControl
uint32_t EventActivityIdControl(int32_t a0, void* a1) { return 0; }

// Stub for [advapi32] EventEnabled
int32_t EventEnabled(int64_t a0, void* a1) { return 0; }

// Stub for [advapi32] EventRegister
uint32_t EventRegister(void* a0, void* a1, void* a2, int64_t* a3) { return 0; }

// Stub for [advapi32] EventUnregister
uint32_t EventUnregister(int64_t a0) { return 0; }

// Stub for [advapi32] EventWrite
uint32_t EventWrite(int64_t a0, void* a1, uint32_t a2, void* a3) { return 0; }

// Stub for [advapi32] EventWriteString
uint32_t EventWriteString(int64_t a0, uint8_t a1, int64_t a2, const uint16_t* a3) { return 0; }

// Stub for [advapi32] EventWriteTransfer
uint32_t EventWriteTransfer(int64_t a0, void* a1, void* a2, void* a3, uint32_t a4, void* a5) { return 0; }

// Stub for [shell32] ExtractAssociatedIcon
intptr_t ExtractAssociatedIcon(void* a0, const uint16_t* a1, int32_t* a2) { return 0; }

// Stub for [kernel32] FillConsoleOutputAttribute
int32_t FillConsoleOutputAttribute(intptr_t a0, int16_t a1, int32_t a2, Coord_t1E4827729C7847AACD1D76E6B30C1B28BE77702D a3, int32_t* a4) { return 0; }

// Stub for [kernel32] FillConsoleOutputCharacter
int32_t FillConsoleOutputCharacter(intptr_t a0, uint16_t a1, int32_t a2, Coord_t1E4827729C7847AACD1D76E6B30C1B28BE77702D a3, int32_t* a4) { return 0; }

// Stub for [kernel32] GetCommModemStatus
int32_t GetCommModemStatus(int32_t a0, uint32_t* a1) { return 0; }

// Stub for [kernel32] GetCommState
int32_t GetCommState(int32_t a0, void* a1) { return 0; }

// Stub for [kernel32] GetConsoleCP
int32_t GetConsoleCP(void) { return 65001; }

// Stub for [kernel32] GetConsoleCursorInfo
int32_t GetConsoleCursorInfo(intptr_t a0, void* a1) { return 0; }

// Stub for [kernel32] GetConsoleMode
int32_t GetConsoleMode(intptr_t a0, int32_t* a1) { return 1; }

// Stub for [kernel32] GetConsoleOutputCP
int32_t GetConsoleOutputCP(void) { return 65001; }

// Stub for [kernel32] GetConsoleScreenBufferInfo
int32_t GetConsoleScreenBufferInfo(intptr_t a0, void* a1) { return 0; }

// Stub for [kernel32] GetConsoleTitle
int32_t GetConsoleTitle(const uint16_t* a0, int32_t a1) { return 0; }

// Stub for [user32] GetDC
intptr_t GetDC(void* a0) { return 0; }

// Stub for [user32] GetDesktopWindow
intptr_t GetDesktopWindow(void) { return 0; }

// Stub for [api_ms_win_core_timezone_l1_1_0] GetDynamicTimeZoneInformationEffectiveYears
uint32_t GetDynamicTimeZoneInformationEffectiveYears(void* a0, uint32_t* a1, uint32_t* a2) { return 0; }

// Stub for [oleaut32] GetErrorInfo
int32_t GetErrorInfo(int32_t a0, void* a1) { return 0; }

// Stub for [user32] GetIconInfo
int32_t GetIconInfo(intptr_t a0, void* a1) { return 0; }

// Stub for [user32] GetKeyState
int16_t GetKeyState(int32_t a0) { return 0; }

// Stub for [kernel32] GetLargestConsoleWindowSize
Coord_t1E4827729C7847AACD1D76E6B30C1B28BE77702D GetLargestConsoleWindowSize(intptr_t a0) { Coord_t1E4827729C7847AACD1D76E6B30C1B28BE77702D c = {80, 25}; return c; }

// Stub for [kernel32] GetNamedPipeHandleStateW
int32_t GetNamedPipeHandleStateW(void* a0, int32_t* a1, intptr_t a2, intptr_t a3, intptr_t a4, intptr_t a5, int32_t a6) { return 0; }

// Stub for [kernel32] GetNamedPipeInfo
int32_t GetNamedPipeInfo(void* a0, int32_t* a1, intptr_t a2, intptr_t a3, intptr_t a4) { return 0; }

// Stub for [advapi32] GetNamedSecurityInfo
int32_t GetNamedSecurityInfo(const uint16_t* a0, int32_t a1, int32_t a2, intptr_t* a3, intptr_t* a4, intptr_t* a5, intptr_t* a6, intptr_t* a7) { return 0; }

// Stub for [advapi32] GetNumberOfEventLogRecords
int32_t GetNumberOfEventLogRecords(intptr_t a0, int32_t* a1) { return 0; }

// Stub for [advapi32] GetOldestEventLogRecord
int32_t GetOldestEventLogRecord(intptr_t a0, int32_t* a1) { return 0; }

// Stub for [kernel32] GetOverlappedResult
int32_t GetOverlappedResult(int32_t a0, intptr_t a1, int32_t* a2, int32_t a3) { return 0; }

// Stub for [advapi32] GetSecurityDescriptorLength
int32_t GetSecurityDescriptorLength(intptr_t a0) { return 0; }

// Stub for [advapi32] GetSecurityInfo
int32_t GetSecurityInfo(void* a0, int32_t a1, int32_t a2, intptr_t* a3, intptr_t* a4, intptr_t* a5, intptr_t* a6, intptr_t* a7) { return 0; }

// Stub for [user32] GetSysColor
uint32_t GetSysColor(int32_t a0) { return 0; }

// Stub for [user32] GetSystemMetrics
int32_t GetSystemMetrics(int32_t a0) { return 0; }

// Stub for [kernel32] GetSystemTimeAdjustment
uint32_t GetSystemTimeAdjustment(int32_t* a0, uint32_t* a1, uint32_t* a2) { return 0; }

// Stub for [api_ms_win_core_timezone_l1_1_0] GetTimeZoneInformationForYear
int32_t GetTimeZoneInformationForYear(uint16_t a0, void* a1, void* a2) { return 0; }

// Stub for [advapi32] ImpersonateNamedPipeClient
int32_t ImpersonateNamedPipeClient(void* a0) { return 1; }

// Stub for [advapi32] IsValidSecurityDescriptor
int32_t IsValidSecurityDescriptor(intptr_t a0) { return 1; }

// Stub for [user32] LoadIcon
intptr_t LoadIcon(void* a0, intptr_t a1) { return 0; }

// Stub for [user32] LoadStringW
int32_t LoadStringW(void* a0, int32_t a1, const uint16_t* a2, int32_t a3) { return 0; }

// Stub for [advapi32] LookupAccountSid
int32_t LookupAccountSid(char* a0, uint8_t* a1, char* a2, uint32_t* a3, char* a4, uint32_t* a5, int32_t* a6) { return 0; }

// Stub for [advapi32] NotifyChangeEventLog
int32_t NotifyChangeEventLog(intptr_t a0, intptr_t a1) { return 0; }

static bool match_nt_pattern(const std::string& pattern, const char* name) {
    if (!name) return false;
    if (pattern.empty() || pattern == "*" || pattern == "*.*") return true;
    std::string norm;
    norm.reserve(pattern.size());
    for (char c : pattern) {
        if (c == '<') norm.push_back('*');
        else if (c == '>') norm.push_back('?');
        else if (c == '"') norm.push_back('.');
        else norm.push_back(c);
    }
    return fnmatch(norm.c_str(), name, 0) == 0;
}

static int32_t posix_errno_to_ntstatus(int err) {
    switch (err) {
        case ENOENT: return (int32_t)0xC0000034; // STATUS_OBJECT_NAME_NOT_FOUND
        case ENOTDIR: return (int32_t)0xC000003A; // STATUS_OBJECT_PATH_NOT_FOUND
        case EEXIST: return (int32_t)0xC0000035; // STATUS_OBJECT_NAME_COLLISION
        case EACCES:
        case EPERM: return (int32_t)0xC0000022; // STATUS_ACCESS_DENIED
        default: return (int32_t)0xC000000F; // STATUS_NO_SUCH_FILE
    }
}

// Implemented [ntdll] NtCreateFile
int32_t NtCreateFile(intptr_t* a0, uint32_t a1, void* a2, void* a3, int64_t* a4, int32_t a5, int32_t a6, uint32_t a7, uint32_t a8, void* a9, uint32_t a10) {
    (void)a4; (void)a5; (void)a6; (void)a9; (void)a10;
    NtIoStatusBlock* iosb = (NtIoStatusBlock*)a3;
    if (!a0 || !a2) {
        if (iosb) { iosb->Status = (int32_t)0xC000000D; iosb->Information = 0; }
        return (int32_t)0xC000000D;
    }
    *a0 = (intptr_t)-1;
    NtObjectAttributes* oa = (NtObjectAttributes*)a2;
    std::string objPath;
    if (oa->ObjectName && oa->ObjectName->Buffer && oa->ObjectName->Length > 0) {
        objPath = utf16_to_utf8_n((const uint16_t*)oa->ObjectName->Buffer, oa->ObjectName->Length / 2);
    }
    std::string path = win32_to_posix_path_str(objPath);
    if (oa->RootDirectory > 0) {
        std::string rootPath;
        pthread_mutex_lock(&s_find_mutex);
        auto it = s_find_handles.find(oa->RootDirectory);
        if (it != s_find_handles.end() && it->second) {
            rootPath = it->second->dir_path;
        }
        pthread_mutex_unlock(&s_find_mutex);
        if (!rootPath.empty()) {
            if (path.empty()) {
                path = rootPath;
            } else if (path[0] != '/') {
                if (rootPath.back() == '/') path = rootPath + path;
                else path = rootPath + "/" + path;
            }
        }
    }
    if (path.empty()) {
        if (iosb) { iosb->Status = (int32_t)0xC0000034; iosb->Information = 0; }
        return (int32_t)0xC0000034;
    }

    bool wantDir = (a8 & 0x00000001u) != 0; // FILE_DIRECTORY_FILE
    struct stat st;
    bool exists = (stat(path.c_str(), &st) == 0);
    if ((exists && S_ISDIR(st.st_mode)) || wantDir) {
        if (!exists && (a7 == 2u || a7 == 3u)) {
            ensure_parent_dirs(path);
            mkdir(path.c_str(), 0755);
            exists = (stat(path.c_str(), &st) == 0);
        }
        if (!exists) {
            int32_t stErr = (int32_t)0xC0000034;
            if (iosb) { iosb->Status = stErr; iosb->Information = 0; }
            return stErr;
        }
        DIR* d = opendir(path.c_str());
        if (!d) {
            int32_t stErr = posix_errno_to_ntstatus(errno);
            if (iosb) { iosb->Status = stErr; iosb->Information = 0; }
            return stErr;
        }
        FindFileContext* ctx = new FindFileContext();
        ctx->dir = d;
        ctx->dir_path = path;
        ctx->pattern = "*";
        pthread_mutex_lock(&s_find_mutex);
        intptr_t handle = ++s_next_find_handle;
        s_find_handles[handle] = ctx;
        pthread_mutex_unlock(&s_find_mutex);
        *a0 = handle;
        if (iosb) { iosb->Status = 0; iosb->Information = 1; }
        return 0;
    }

    int flags = 0;
    bool reqWrite = (a1 & 0x40000000u) != 0 || (a1 & 0x00000002u) != 0 || (a1 & 0x00000004u) != 0;
    bool reqRead = (a1 & 0x80000000u) != 0 || (a1 & 0x00000001u) != 0;
    if (reqRead && reqWrite) flags |= O_RDWR;
    else if (reqWrite) flags |= O_WRONLY;
    else flags |= O_RDONLY;

    if (a7 == 0u || a7 == 5u) { flags |= O_CREAT | O_TRUNC; ensure_parent_dirs(path); }
    else if (a7 == 2u) { flags |= O_CREAT | O_EXCL; ensure_parent_dirs(path); }
    else if (a7 == 3u) { flags |= O_CREAT; ensure_parent_dirs(path); }
    else if (a7 == 4u) { flags |= O_TRUNC; }

    int fd = open(path.c_str(), flags, 0666);
    if (fd < 0) {
        int32_t stErr = posix_errno_to_ntstatus(errno);
        if (iosb) { iosb->Status = stErr; iosb->Information = 0; }
        return stErr;
    }
    *a0 = (intptr_t)fd;
    if (iosb) { iosb->Status = 0; iosb->Information = exists ? 1 : 2; }
    return 0;
}

// Implemented [ntdll] NtQueryDirectoryFile
int32_t NtQueryDirectoryFile(intptr_t a0, intptr_t a1, intptr_t a2, intptr_t a3, void* a4, intptr_t a5, uint32_t a6, uint32_t a7, uint8_t a8, void* a9, uint8_t a10) {
    (void)a1; (void)a2; (void)a3;
    NtIoStatusBlock* iosb = (NtIoStatusBlock*)a4;
    uint8_t* outBuf = (uint8_t*)a5;
    uint32_t bufLen = a6;
    uint32_t infoClass = a7;
    bool singleEntry = (a8 != 0);
    NtUnicodeString* fileNamePattern = (NtUnicodeString*)a9;
    bool restartScan = (a10 != 0);

    if (infoClass != 2u || !outBuf || bufLen < 72u) {
        if (iosb) { iosb->Status = (int32_t)0xC000000D; iosb->Information = 0; }
        return (int32_t)0xC000000D;
    }

    pthread_mutex_lock(&s_find_mutex);
    auto it = s_find_handles.find(a0);
    if (it == s_find_handles.end() || !it->second || !it->second->dir) {
        pthread_mutex_unlock(&s_find_mutex);
        if (iosb) { iosb->Status = (int32_t)0xC0000008; iosb->Information = 0; }
        return (int32_t)0xC0000008; // STATUS_INVALID_HANDLE
    }
    FindFileContext* ctx = it->second;

    if (restartScan) {
        rewinddir(ctx->dir);
    }
    if (fileNamePattern && fileNamePattern->Buffer && fileNamePattern->Length > 0) {
        std::string pat = utf16_to_utf8_n((const uint16_t*)fileNamePattern->Buffer, fileNamePattern->Length / 2);
        if (!pat.empty()) {
            ctx->pattern = pat;
        }
    }

    uint32_t cursor = 0;
    NtFileFullDirInformation* prev = nullptr;
    uint32_t prevCursor = 0;
    bool bufferOverflowFirst = false;
    std::vector<uint16_t> u16name;

    while (cursor < bufLen) {
        long pos = telldir(ctx->dir);
        struct dirent* de = readdir(ctx->dir);
        if (!de) break;
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0) continue;
        if (!match_nt_pattern(ctx->pattern, de->d_name)) continue;

        utf8_to_utf16_vec(de->d_name, u16name);
        uint32_t nameBytes = (uint32_t)(u16name.size() * sizeof(uint16_t));
        uint32_t unalignedSize = 68u + nameBytes;
        if (cursor + unalignedSize > bufLen) {
            seekdir(ctx->dir, pos);
            if (!prev) bufferOverflowFirst = true;
            break;
        }

        memset(outBuf + cursor, 0, unalignedSize);
        NtFileFullDirInformation* info = (NtFileFullDirInformation*)(outBuf + cursor);
        std::string fullPath = (ctx->dir_path.back() == '/') ? (ctx->dir_path + de->d_name) : (ctx->dir_path + "/" + de->d_name);
        struct stat st;
        if (stat(fullPath.c_str(), &st) == 0) {
            bool isDir = S_ISDIR(st.st_mode);
            info->FileAttributes = isDir ? 0x10 : 0x80;
            int64_t sizeVal = isDir ? 0 : (int64_t)st.st_size;
            info->EndOfFile = sizeVal;
            info->AllocationSize = sizeVal;
            uint32_t lo = 0, hi = 0;
            posix_time_to_filetime(st.st_mtime, 0, &lo, &hi);
            int64_t ft = ((int64_t)hi << 32) | lo;
            info->CreationTime = ft;
            info->LastAccessTime = ft;
            info->LastWriteTime = ft;
            info->ChangeTime = ft;
        } else {
            info->FileAttributes = (de->d_type == DT_DIR) ? 0x10 : 0x80;
        }
        info->FileNameLength = nameBytes;
        info->EaSize = 0;
        if (nameBytes > 0) {
            memcpy(info->FileName, u16name.data(), nameBytes);
        }

        if (prev) {
            prev->NextEntryOffset = cursor - prevCursor;
        }
        prev = info;
        prevCursor = cursor;

        uint32_t nextAligned = (cursor + unalignedSize + 7u) & ~7u;
        if (nextAligned > cursor && nextAligned <= bufLen) {
            if (nextAligned > cursor + unalignedSize) {
                memset(outBuf + cursor + unalignedSize, 0, nextAligned - (cursor + unalignedSize));
            }
            cursor = nextAligned;
        } else {
            cursor = bufLen;
        }

        if (singleEntry) break;
    }

    intptr_t totalBytes = prev ? (intptr_t)(prevCursor + 68u + prev->FileNameLength) : 0;
    if (prev) prev->NextEntryOffset = 0;
    pthread_mutex_unlock(&s_find_mutex);

    if (bufferOverflowFirst) {
        if (iosb) { iosb->Status = (int32_t)0x80000005; iosb->Information = 0; }
        return (int32_t)0x80000005;
    }
    if (!prev) {
        int32_t noMore = (int32_t)0x80000006; // STATUS_NO_MORE_FILES
        if (iosb) { iosb->Status = noMore; iosb->Information = 0; }
        return noMore;
    }
    if (iosb) { iosb->Status = 0; iosb->Information = totalBytes; }
    return 0;
}

// Stub for [oleaut32] OleCreatePictureIndirect
int32_t OleCreatePictureIndirect(void* a0, void* a1, int32_t a2, void* a3) { return 0; }

// Stub for [advapi32] OpenEventLog
intptr_t OpenEventLog(char* a0, char* a1) { return 0; }

// Stub for [kernel32] PeekConsoleInput
int32_t PeekConsoleInput(intptr_t a0, void* a1, int32_t a2, int32_t* a3) { return 0; }

// Stub for [kernel32] PurgeComm
int32_t PurgeComm(int32_t a0, uint32_t a1) { return 0; }

// Stub for [kernel32] ReadConsoleInput
int32_t ReadConsoleInput(intptr_t a0, void* a1, int32_t a2, int32_t* a3) { return 0; }

// Stub for [kernel32] ReadConsoleOutput
int32_t ReadConsoleOutput(intptr_t a0, void* a1, Coord_t1E4827729C7847AACD1D76E6B30C1B28BE77702D a2, Coord_t1E4827729C7847AACD1D76E6B30C1B28BE77702D a3, void* a4) { return 0; }

// Stub for [kernel32] ReadDirectoryChangesW
int32_t ReadDirectoryChangesW(void* a0, uint8_t* a1, uint32_t a2, int32_t a3, int32_t a4, int32_t* a5, void* a6, intptr_t a7) { return 0; }

// Stub for [advapi32] ReadEventLog
int32_t ReadEventLog(intptr_t a0, int32_t a1, int32_t a2, uint8_t* a3, int32_t a4, int32_t* a5, int32_t* a6) { return 0; }

// Stub for [advapi32] RegCloseKey
int32_t RegCloseKey(intptr_t a0) { return 0; }

// Stub for [advapi32] RegConnectRegistryW
int32_t RegConnectRegistryW(const uint16_t* a0, void* a1, void** a2) { return 53; }

// Stub for [advapi32] RegCreateKeyExW
int32_t RegCreateKeyExW(void* a0, const uint16_t* a1, int32_t a2, const uint16_t* a3, int32_t a4, int32_t a5, void* a6, void** a7, int32_t* a8) { return 5; }

// Stub for [advapi32] RegDeleteKeyExW
int32_t RegDeleteKeyExW(void* a0, const uint16_t* a1, int32_t a2, int32_t a3) { return 2; }

// Stub for [advapi32] RegDeleteValueW
int32_t RegDeleteValueW(void* a0, const uint16_t* a1) { return 2; }

// Stub for [advapi32] RegEnumKeyExW
int32_t RegEnumKeyExW(void* a0, int32_t a1, const uint16_t* a2, int32_t* a3, int32_t* a4, const uint16_t* a5, int32_t* a6, int64_t* a7) { return 259; }

// Stub for [advapi32] RegEnumValueW
int32_t RegEnumValueW(void* a0, int32_t a1, const uint16_t* a2, int32_t* a3, intptr_t a4, int32_t* a5, uint8_t* a6, int32_t* a7) { return 259; }

// Stub for [advapi32] RegFlushKey
int32_t RegFlushKey(void* a0) { return 0; }

// Stub for [advapi32] RegOpenKeyExW
int32_t RegOpenKeyExW(void* a0, const uint16_t* a1, int32_t a2, int32_t a3, void** a4) { return 2; }

// Stub for [advapi32] RegQueryInfoKeyW
int32_t RegQueryInfoKeyW(void* a0, const uint16_t* a1, int32_t* a2, intptr_t a3, int32_t* a4, int32_t* a5, int32_t* a6, int32_t* a7, int32_t* a8, int32_t* a9, int32_t* a10, int32_t* a11) { return 0; }

// Stub for [advapi32] RegQueryValueExW
int32_t RegQueryValueExW(void* a0, const uint16_t* a1, int32_t* a2, int32_t* a3, uint8_t* a4, int32_t* a5) { return 2; }

// Stub for [advapi32] RegSetValueExW
int32_t RegSetValueExW(void* a0, const uint16_t* a1, int32_t a2, int32_t a3, uint8_t* a4, int32_t a5) { return 5; }

// Stub for [advapi32] RegisterEventSource
intptr_t RegisterEventSource(char* a0, char* a1) { return 0; }

// Stub for [advapi32] RegisterServiceCtrlHandler
intptr_t RegisterServiceCtrlHandler(const uint16_t* a0, void* a1) { return 0; }

// Stub for [advapi32] RegisterServiceCtrlHandlerEx
intptr_t RegisterServiceCtrlHandlerEx(const uint16_t* a0, void* a1, intptr_t a2) { return 0; }

// Stub for [user32] ReleaseDC
int32_t ReleaseDC(void* a0, void* a1) { return 1; }

// Stub for [advapi32] ReportEvent
int32_t ReportEvent(intptr_t a0, uint16_t a1, uint16_t a2, uint32_t a3, intptr_t a4, uint16_t a5, uint32_t a6, void* a7, uint8_t* a8) { return 0; }

// Stub for [advapi32] RevertToSelf
int32_t RevertToSelf(void) { return 1; }

// Implemented [ntdll] RtlNtStatusToDosError
uint32_t RtlNtStatusToDosError(int32_t a0) {
    switch ((uint32_t)a0) {
        case 0x00000000u: return 0u;   // ERROR_SUCCESS
        case 0x80000005u: return 234u; // ERROR_MORE_DATA
        case 0x80000006u: return 18u;  // ERROR_NO_MORE_FILES
        case 0xC000000Fu:
        case 0xC0000034u: return 2u;   // ERROR_FILE_NOT_FOUND
        case 0xC000003Au: return 3u;   // ERROR_PATH_NOT_FOUND
        case 0xC0000022u: return 5u;   // ERROR_ACCESS_DENIED
        case 0xC0000008u: return 6u;   // ERROR_INVALID_HANDLE
        case 0xC000000Du: return 87u;  // ERROR_INVALID_PARAMETER
        case 0xC0000035u: return 183u; // ERROR_ALREADY_EXISTS
        default: return 2u;
    }
}

// Stub for [kernel32] SetCommState
int32_t SetCommState(int32_t a0, void* a1) { return 0; }

// Stub for [kernel32] SetCommTimeouts
int32_t SetCommTimeouts(int32_t a0, void* a1) { return 0; }

// Stub for [kernel32] SetConsoleCtrlHandler
int32_t SetConsoleCtrlHandler(void* a0, int32_t a1) { return 0; }

// Stub for [kernel32] SetConsoleCursorInfo
int32_t SetConsoleCursorInfo(intptr_t a0, void* a1) { return 0; }

// Stub for [kernel32] SetConsoleCursorPosition
int32_t SetConsoleCursorPosition(intptr_t a0, Coord_t1E4827729C7847AACD1D76E6B30C1B28BE77702D a1) { return 0; }

// Stub for [kernel32] SetConsoleMode
int32_t SetConsoleMode(intptr_t a0, int32_t a1) { return 1; }

// Stub for [kernel32] SetConsoleScreenBufferSize
int32_t SetConsoleScreenBufferSize(intptr_t a0, Coord_t1E4827729C7847AACD1D76E6B30C1B28BE77702D a1) { return 0; }

// Stub for [kernel32] SetConsoleTextAttribute
int32_t SetConsoleTextAttribute(intptr_t a0, int16_t a1) { return 0; }

// Stub for [kernel32] SetConsoleTitle
int32_t SetConsoleTitle(const uint16_t* a0) { return 0; }

// Stub for [kernel32] SetConsoleWindowInfo
int32_t SetConsoleWindowInfo(intptr_t a0, int32_t a1, void* a2) { return 0; }

// Stub for [oleaut32] SetErrorInfo
int32_t SetErrorInfo(int32_t a0, void* a1) { return 0; }

// Stub for [kernel32] SetNamedPipeHandleState
int32_t SetNamedPipeHandleState(void* a0, int32_t* a1, intptr_t a2, intptr_t a3) { return 0; }

// Stub for [advapi32] SetNamedSecurityInfo
int32_t SetNamedSecurityInfo(const uint16_t* a0, int32_t a1, int32_t a2, uint8_t* a3, uint8_t* a4, uint8_t* a5, uint8_t* a6) { return 0; }

// Stub for [advapi32] SetSecurityInfo
int32_t SetSecurityInfo(void* a0, int32_t a1, int32_t a2, uint8_t* a3, uint8_t* a4, uint8_t* a5, uint8_t* a6) { return 0; }

// Stub for [kernel32] SetWaitableTimer
int32_t SetWaitableTimer(void* a0, int64_t* a1, int32_t a2, intptr_t a3, intptr_t a4, int32_t a5) { return 0; }

// Stub for [kernel32] SetupComm
int32_t SetupComm(int32_t a0, int32_t a1, int32_t a2) { return 0; }

// Stub for [api_ms_win_core_threadpool_l1_2_0] StartThreadpoolIo
void StartThreadpoolIo(void* a0) { }

// Stub for [advapi32] SystemFunction040
int32_t SystemFunction040(uint8_t* a0, uint32_t a1, uint32_t a2) { return 0; }

// Stub for [advapi32] SystemFunction041
int32_t SystemFunction041(uint8_t* a0, uint32_t a1, uint32_t a2) { return 0; }

// Stub for [user32] SystemParametersInfo
int32_t SystemParametersInfo(int32_t a0, int32_t a1, void* a2, int32_t a3) { return 1; }

// Stub for [kernel32] WaitNamedPipeW
int32_t WaitNamedPipeW(const uint16_t* a0, int32_t a1) { return 0; }

// Stub for [kernel32] WriteConsoleOutput
int32_t WriteConsoleOutput(intptr_t a0, void* a1, Coord_t1E4827729C7847AACD1D76E6B30C1B28BE77702D a2, Coord_t1E4827729C7847AACD1D76E6B30C1B28BE77702D a3, void* a4) { return 0; }


} // extern "C"
