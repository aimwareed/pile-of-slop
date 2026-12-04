#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace aw {

class DiskFilePath {
public:
    DiskFilePath() = default;
    DiskFilePath(const wchar_t* path);
    DiskFilePath(std::wstring path) : m_path(std::move(path)) {}

    const std::wstring& Get() const { return m_path; }
    operator const wchar_t*() const { return m_path.c_str(); }
    operator std::wstring_view();

private:
    std::wstring m_path;
};

class DiskFile {
public:
    static void* const InvalidFile;
    enum class OpenMode : int {
        Read = 0,
        Write = 1,
        ReadWrite = 2
    };

    DiskFile() = default;
    explicit DiskFile(void* handle) : m_handle(handle) {}
    ~DiskFile();

    DiskFile(const DiskFile&) = delete;
    DiskFile& operator=(const DiskFile&) = delete;
    DiskFile(DiskFile&& other) noexcept;
    DiskFile& operator=(DiskFile&& other) noexcept;

    explicit operator bool() const;

    void Close();
    bool Read(void* buffer, int bytes);
    std::string ReadAsString();
    int Size();
    bool Write(void* buffer, int bytes);

    static void Delete(DiskFilePath path);
    static void Enumerate(std::vector<DiskFilePath>& outPaths, DiskFilePath subDir);
    static DiskFilePath GetRootDirectory();
    static DiskFile Open(DiskFilePath path, OpenMode mode);
    static void Rename(DiskFilePath oldPath, DiskFilePath newPath);
    static bool ValidateLocalPath(DiskFilePath path);

private:
    void* m_handle = InvalidFile;
};

} // namespace aw
