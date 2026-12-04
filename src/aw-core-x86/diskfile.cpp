#include "diskfile.hpp"
#include "loaderdata.hpp"
#include "string.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstring>
#include <cwchar>

namespace aw {

void* const DiskFile::InvalidFile = INVALID_HANDLE_VALUE;

DiskFilePath::DiskFilePath(const wchar_t* path) {
    if (path) m_path.assign(path, std::wcslen(path));
}

DiskFilePath::operator std::wstring_view() {
    return {m_path.data(), m_path.size()};
}

DiskFile::~DiskFile() {
    if (m_handle != InvalidFile) {
        CloseHandle(m_handle);
    }
}

DiskFile::DiskFile(DiskFile&& other) noexcept : m_handle(other.m_handle) {
    other.m_handle = InvalidFile;
}

DiskFile& DiskFile::operator=(DiskFile&& other) noexcept {
    if (this != &other) {
        if (m_handle != InvalidFile) {
            CloseHandle(m_handle);
        }
        m_handle = other.m_handle;
        other.m_handle = InvalidFile;
    }
    return *this;
}

DiskFile::operator bool() const {
    return m_handle != InvalidFile;
}

void DiskFile::Close() {
    if (m_handle != InvalidFile) {
        CloseHandle(m_handle);
        m_handle = InvalidFile;
    }
}

// devldr 0x4641E0
std::uint64_t DiskFile::GetLastWriteTime() const {
    FILETIME lastWriteTime;
    if (!GetFileTime(m_handle, nullptr, nullptr, &lastWriteTime)) {
        return 0;
    }

    return (static_cast<std::uint64_t>(lastWriteTime.dwHighDateTime) << 32) |
           lastWriteTime.dwLowDateTime;
}

bool DiskFile::ValidateLocalPath(DiskFilePath path) {
    const std::wstring& s = path.Get();
    for (size_t i = 0; i < s.size(); ++i) {
        const wchar_t ch = s[i];
        if (ch == L':') {
            return false;
        }
        if ((ch == L'/' || ch == L'\\') && (i == 0 || s[i - 1] == L'.')) {
            return false;
        }
    }
    return true;
}

DiskFilePath DiskFile::GetRootDirectory() {
    std::string utf8 = UTF16ToUTF8(GetLoaderData()->GetRootDirectory());
    if (utf8.size() >= 4 && utf8.rfind("\\??\\", 0) == 0) {
        utf8.erase(0, 4);
    }
    return DiskFilePath(UTF8ToUTF16(utf8));
}

void DiskFile::Delete(DiskFilePath path) {
    if (!ValidateLocalPath(path)) {
        return;
    }
    std::wstring fullPath = GetRootDirectory().Get() + path.Get();
    DeleteFileW(fullPath.c_str());
}

void DiskFile::Enumerate(std::vector<DiskFilePath>& outPaths, DiskFilePath subDir) {
    std::wstring searchPath = GetRootDirectory().Get();
    if (!subDir.Get().empty()) {
        searchPath += subDir.Get();
        searchPath.push_back(L'/');
    }
    searchPath.push_back(L'*');

    WIN32_FIND_DATAW findData{};
    HANDLE hFind = FindFirstFileW(searchPath.c_str(), &findData);
    if (hFind == INVALID_HANDLE_VALUE) {
        return;
    }

    do {
        std::wstring entryPath = subDir.Get().empty()
                               ? std::wstring(findData.cFileName)
                               : (subDir.Get() + L"/" + findData.cFileName);
        if ((findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            if (findData.cFileName[0] != L'.') {
                Enumerate(outPaths, DiskFilePath(entryPath));
            }
        } else {
            outPaths.push_back(DiskFilePath(entryPath));
        }
    } while (FindNextFileW(hFind, &findData));

    FindClose(hFind);
}

DiskFile DiskFile::Open(DiskFilePath path, OpenMode mode) {
    if (!ValidateLocalPath(path)) {
        return DiskFile();
    }

    const std::wstring root = GetRootDirectory().Get();
    std::wstring fullPath = root + path.Get();

    if (mode == OpenMode::Write || mode == OpenMode::ReadWrite) {
        std::wstring directoryPath = DiskFilePath(fullPath.c_str()).Get();
        for (size_t i = root.size(); i < directoryPath.size(); ++i) {
            const wchar_t separator = directoryPath[i];
            if (separator == L'/' || separator == L'\\') {
                directoryPath[i] = L'\0';
                CreateDirectoryW(directoryPath.c_str(), nullptr);
                directoryPath[i] = separator;
            }
        }
    }

    return OpenNativePath(fullPath, mode);
}

// devldr 0x464590 opens a path after the caller has resolved it.
DiskFile DiskFile::OpenNativePath(const std::wstring& path, OpenMode mode) {
    DWORD access = 0;
    DWORD creation = 0;
    switch (mode) {
        case OpenMode::Read:
            access = GENERIC_READ;
            creation = OPEN_EXISTING;
            break;
        case OpenMode::Write:
            access = GENERIC_WRITE;
            creation = CREATE_ALWAYS;
            break;
        case OpenMode::ReadWrite:
            access = FILE_APPEND_DATA;
            creation = OPEN_ALWAYS;
            break;
    }

    HANDLE h = CreateFileW(
        path.c_str(),
        access,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        nullptr,
        creation,
        FILE_ATTRIBUTE_NORMAL,
        nullptr);
    return DiskFile(h);
}

bool DiskFile::Read(void* buffer, int bytes) {
    DWORD read = 0;
    return ReadFile(m_handle, buffer, static_cast<DWORD>(bytes), &read, nullptr) &&
           read == static_cast<DWORD>(bytes);
}

// devldr 0x464670
std::vector<unsigned char> DiskFile::ReadAsBytes() {
    const int size = Size();
    std::vector<unsigned char> bytes(size);
    if (!Read(bytes.data(), size)) {
        return {};
    }
    return bytes;
}

std::string DiskFile::ReadAsString() {
    DWORD fileSize = GetFileSize(m_handle, nullptr);
    if (fileSize == INVALID_FILE_SIZE || fileSize == 0) {
        return {};
    }
    if (fileSize > 0x7FFFFFFFu) {
        fileSize = 0x7FFFFFFFu;
    }
    std::string out(fileSize, '\0');
    DWORD read = 0;
    if (ReadFile(m_handle, out.data(), fileSize, &read, nullptr) && read == fileSize) {
        return out;
    }
    return {};
}

void DiskFile::Rename(DiskFilePath oldPath, DiskFilePath newPath) {
    if (!ValidateLocalPath(oldPath) || !ValidateLocalPath(newPath)) {
        return;
    }
    const std::wstring root = GetRootDirectory().Get();
    MoveFileW((root + oldPath.Get()).c_str(), (root + newPath.Get()).c_str());
}

int DiskFile::Size() {
    DWORD fileSize = GetFileSize(m_handle, nullptr);
    if (fileSize == INVALID_FILE_SIZE) {
        return 0;
    }
    if (fileSize > 0x7FFFFFFFu) {
        return 0x7FFFFFFF;
    }
    return static_cast<int>(fileSize);
}

bool DiskFile::Write(void* buffer, int bytes) {
    DWORD written = 0;
    return WriteFile(m_handle, buffer, static_cast<DWORD>(bytes), &written, nullptr) &&
           written == static_cast<DWORD>(bytes);
}

} // namespace aw
