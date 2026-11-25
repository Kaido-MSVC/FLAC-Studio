#include "io.hpp"

#include <QDir>
#include <QFileInfo>
#include <QUuid>
#include <cstddef>
#include <cstring>
#include <fcntl.h>
#include <io.h>
#include <utility>
#include <windows.h>
#include <winternl.h>

using namespace Qt::StringLiterals;

// Windows 檔案資訊類別 FileRenameInformation。使用原生同目錄名稱語意。
enum class NativeFileInformation : ULONG { rename = 10 };
extern "C" NTSTATUS NTAPI NtSetInformationFile(HANDLE file, IO_STATUS_BLOCK* status, void* information,
    ULONG length, NativeFileInformation kind);

namespace studio::detail {
namespace {

QString nativePath(const QString& path)
{
    const auto name = QDir::toNativeSeparators(QDir::cleanPath(QFileInfo(path).absoluteFilePath()));
    if (path.isEmpty() || name.startsWith(u"\\\\?\\") || name.startsWith(u"\\\\.\\") ||
        name.size() > 32750 || name.contains(QChar::Null) || name.indexOf(u':', 2) >= 0) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Invalid file path: %1")).arg(path)};
    }
    return name.startsWith(u"\\\\") ? u"\\\\?\\UNC\\"_s + name.mid(2) : u"\\\\?\\"_s + name;
}

const wchar_t* wide(const QString& name) { return reinterpret_cast<const wchar_t*>(name.utf16()); }

bool usableComponent(QStringView name)
{
    if (name.isEmpty() || name.size() > 255 || name.endsWith(u'.') || name.endsWith(u' ') ||
        name.contains(u'/') || name.contains(u'\\') || name.contains(u':') || name.contains(QChar::Null)) {
        return false;
    }
    const auto separator = name.indexOf(u'.');
    const auto stem = (separator < 0 ? name : name.first(separator)).trimmed().toString().toUpper();
    if (stem == u"CON" || stem == u"PRN" || stem == u"AUX" || stem == u"NUL" ||
        stem == u"CONIN$" || stem == u"CONOUT$") {
        return false;
    }
    return stem.size() != 4 || (!stem.startsWith(u"COM") && !stem.startsWith(u"LPT")) ||
        !QStringView(u"123456789¹²³").contains(stem.back());
}

struct NativeFile {
    HANDLE handle;
    DWORD error;
};

NativeFile openChild(HANDLE parent, QStringView name, ACCESS_MASK access, ULONG sharing,
                     ULONG disposition, ULONG flags)
{
    const auto bytes = USHORT(name.size() * sizeof(wchar_t));
    UNICODE_STRING leaf{bytes, bytes, const_cast<wchar_t*>(reinterpret_cast<const wchar_t*>(name.utf16()))};
    OBJECT_ATTRIBUTES attributes{};
    InitializeObjectAttributes(&attributes, &leaf, OBJ_CASE_INSENSITIVE | OBJ_DONT_REPARSE, parent, nullptr);
    IO_STATUS_BLOCK io{};
    HANDLE handle{};
    const auto status = NtCreateFile(&handle, access | SYNCHRONIZE, &attributes, &io, nullptr,
        FILE_ATTRIBUTE_NORMAL, sharing, disposition,
        flags | FILE_OPEN_REPARSE_POINT | FILE_SYNCHRONOUS_IO_NONALERT, nullptr, 0);
    return status < 0 ? NativeFile{INVALID_HANDLE_VALUE, RtlNtStatusToDosError(status)}
                      : NativeFile{handle, ERROR_SUCCESS};
}

void adopt(QFile& file, HANDLE handle, bool writable)
{
    const auto descriptor = _open_osfhandle(reinterpret_cast<intptr_t>(handle),
        (writable ? _O_RDWR : _O_RDONLY) | _O_BINARY);
    if (descriptor < 0) {
        CloseHandle(handle);
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot create a file descriptor."))};
    }
    const auto mode = writable ? QIODevice::ReadWrite : QIODevice::ReadOnly;
    if (!file.open(descriptor, mode, QFileDevice::AutoCloseHandle)) {
        _close(descriptor);
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot open the file stream: %1")).arg(file.errorString())};
    }
}

bool deleteOnClose(HANDLE handle, bool enabled) noexcept
{
    FILE_DISPOSITION_INFO_EX info{DWORD(FILE_DISPOSITION_FLAG_ON_CLOSE |
        (enabled ? FILE_DISPOSITION_FLAG_DELETE : FILE_DISPOSITION_FLAG_DO_NOT_DELETE))};
    return SetFileInformationByHandle(handle, FileDispositionInfoEx, &info, sizeof(info));
}

} // namespace

struct DirectoryPathLock::Handles {
    struct Close {
        void operator()(void* handle) const { CloseHandle(handle); }
    };
    std::vector<std::unique_ptr<void, Close>> directories;
};

DirectoryPathLock::DirectoryPathLock(const QString& path, bool create, bool list)
    : handles_(std::make_unique<Handles>())
{
    const auto absolute = QDir::cleanPath(QFileInfo(path).absoluteFilePath());
    // UNC 的伺服器與共用名稱同磁碟機根目錄，均從既有命名空間開啟。
    qsizetype root = 3;
    if (absolute.startsWith(u"//")) {
        const auto server = absolute.indexOf(u'/', 2);
        root = server > 2 ? absolute.indexOf(u'/', server + 1) + 1 : 0;
        if (!root && server > 2 && server + 1 < absolute.size()) {
            root = absolute.size();
        }
    }
    const auto fail = [&](DWORD code) {
        return Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot safely access folder %1 (Windows error %2).")).arg(path).arg(code)};
    };
    if (!root || absolute.size() < root ||
        (!absolute.startsWith(u"//") && (absolute[1] != u':' || absolute[2] != u'/'))) {
        throw fail(ERROR_INVALID_NAME);
    }
    nativePath(absolute);
    constexpr DWORD sharing = FILE_SHARE_READ | FILE_SHARE_WRITE;
    const auto access = [&](bool last) -> DWORD {
        return FILE_TRAVERSE | FILE_READ_ATTRIBUTES | (last && list ? FILE_LIST_DIRECTORY : 0);
    };
    const auto pin = [&](NativeFile entry) {
        if (entry.handle == INVALID_HANDLE_VALUE) {
            throw fail(entry.error);
        }
        std::unique_ptr<void, Handles::Close> locked(entry.handle);
        FILE_ATTRIBUTE_TAG_INFO attributes{};
        if (!GetFileInformationByHandleEx(entry.handle, FileAttributeTagInfo, &attributes, sizeof(attributes))) {
            throw fail(GetLastError());
        }
        if (!(attributes.FileAttributes & FILE_ATTRIBUTE_DIRECTORY) ||
            (attributes.FileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
            throw fail(ERROR_DIRECTORY);
        }
        handles_->directories.push_back(std::move(locked));
    };
    const auto rootPath = nativePath(absolute.first(root));
    const auto rootHandle = CreateFileW(wide(rootPath), access(root == absolute.size()), sharing,
        nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    pin({rootHandle, rootHandle == INVALID_HANDLE_VALUE ? GetLastError() : ERROR_SUCCESS});
    for (auto component = root; component < absolute.size();) {
        auto end = absolute.indexOf(u'/', component);
        if (end < 0) {
            end = absolute.size();
        }
        const auto name = QStringView(absolute).sliced(component, end - component);
        if (!usableComponent(name)) {
            throw fail(ERROR_INVALID_NAME);
        }
        // 每一層只從已取得的目錄控制代碼解析單一名稱。
        pin(openChild(handle(), name, access(end == absolute.size()), sharing,
            create ? FILE_OPEN_IF : FILE_OPEN, FILE_DIRECTORY_FILE));
        component = end + 1;
    }
}

DirectoryPathLock::~DirectoryPathLock() = default;

void* DirectoryPathLock::handle() const { return handles_->directories.back().get(); }

void DirectoryPathLock::visitEntries(const std::function<void(QString, bool, bool)>& visitor) const
{
    alignas(FILE_ID_BOTH_DIR_INFO) std::array<std::byte, 8192> buffer{};
    auto query = FileIdBothDirectoryRestartInfo;
    const auto fail = [] {
        return Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot enumerate the source folder safely."))};
    };
    while (GetFileInformationByHandleEx(handle(), query, buffer.data(), DWORD(buffer.size()))) {
        query = FileIdBothDirectoryInfo;
        constexpr auto headerSize = offsetof(FILE_ID_BOTH_DIR_INFO, FileName);
        for (std::size_t offset = 0;;) {
            if (offset > buffer.size() - headerSize) {
                throw fail();
            }
            FILE_ID_BOTH_DIR_INFO entry{};
            std::memcpy(&entry, buffer.data() + offset, headerSize);
            const auto nameBytes = entry.FileNameLength;
            if (!nameBytes || nameBytes % sizeof(QChar) || nameBytes > buffer.size() - offset - headerSize) {
                throw fail();
            }
            QString name(qsizetype(nameBytes / sizeof(QChar)), Qt::Uninitialized);
            std::memcpy(name.data(), buffer.data() + offset + headerSize, nameBytes);
            if (name != u"." && name != u"..") {
                visitor(std::move(name), (entry.FileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0,
                    (entry.FileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0);
            }
            if (!entry.NextEntryOffset) {
                break;
            }
            if (entry.NextEntryOffset < headerSize + nameBytes || entry.NextEntryOffset > buffer.size() - offset) {
                throw fail();
            }
            offset += entry.NextEntryOffset;
        }
    }
    if (const auto code = GetLastError(); code != ERROR_NO_MORE_FILES && code != ERROR_FILE_NOT_FOUND) {
        throw fail();
    }
}

void openSource(QFile& file, const QString& path)
{
    nativePath(path);
    const QFileInfo source(path);
    const auto name = source.fileName();
    if (!usableComponent(name)) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Invalid file path: %1")).arg(path)};
    }
    const DirectoryPathLock parent(source.absolutePath());
    const auto [handle, code] = openChild(parent.handle(), name, GENERIC_READ, FILE_SHARE_READ,
        FILE_OPEN, FILE_NON_DIRECTORY_FILE | FILE_SEQUENTIAL_ONLY);
    if (handle == INVALID_HANDLE_VALUE) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot open source file %1 (Windows error %2).")).arg(path).arg(code)};
    }
    FILE_ATTRIBUTE_TAG_INFO attributes{};
    if (GetFileType(handle) != FILE_TYPE_DISK ||
        !GetFileInformationByHandleEx(handle, FileAttributeTagInfo, &attributes, sizeof(attributes)) ||
        (attributes.FileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)) {
        CloseHandle(handle);
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The audio source must be a regular file."))};
    }
    adopt(file, handle, false);
}

AtomicOutput::AtomicOutput(const QString& path)
    : parents_(QFileInfo(path).absolutePath()), destination_(QFileInfo(path).fileName())
{
    nativePath(path);
    if (!usableComponent(destination_)) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Invalid file path: %1")).arg(path)};
    }
    const auto temporary = u".flac-studio-"_s + QUuid::createUuid().toString(QUuid::Id128) + u".part"_s;
    const auto [handle, error] = openChild(parents_.handle(), temporary,
        GENERIC_READ | GENERIC_WRITE | DELETE, 0, FILE_CREATE, FILE_NON_DIRECTORY_FILE | FILE_DELETE_ON_CLOSE);
    if (handle == INVALID_HANDLE_VALUE) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot create a temporary file in the output folder (Windows error %1).")).arg(error)};
    }
    if (!deleteOnClose(handle, true)) {
        const auto code = GetLastError();
        CloseHandle(handle);
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "The file system cannot guarantee temporary file cleanup (Windows error %1).")).arg(code)};
    }
    adopt(file, handle, true);
}

void AtomicOutput::commit(const Control& control)
{
    const auto handle = reinterpret_cast<HANDLE>(_get_osfhandle(file.handle()));
    if (!file.flush() || !FlushFileBuffers(handle)) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot write the verified output to disk."))};
    }
    const auto bytes = std::size_t(destination_.size()) * sizeof(wchar_t);
    const auto length = offsetof(FILE_RENAME_INFO, FileName) + bytes + sizeof(wchar_t);
    std::vector<FILE_RENAME_INFO> buffer((length + sizeof(FILE_RENAME_INFO) - 1) / sizeof(FILE_RENAME_INFO));
    auto& rename = buffer.front();
    rename.ReplaceIfExists = FALSE;
    rename.RootDirectory = nullptr;
    rename.FileNameLength = DWORD(bytes);
    std::memcpy(reinterpret_cast<std::byte*>(buffer.data()) + offsetof(FILE_RENAME_INFO, FileName),
        destination_.utf16(), bytes);

    control.check();
    IO_STATUS_BLOCK io{};
    const auto status = NtSetInformationFile(handle, &io, buffer.data(), ULONG(length), NativeFileInformation::rename);
    if (status < 0) {
        const auto code = RtlNtStatusToDosError(status);
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot commit the verified output. The destination may already exist (Windows error %1).")).arg(code)};
    }
    if (!deleteOnClose(handle, false)) {
        throw Error{coreText(QT_TRANSLATE_NOOP("StudioCore", "Cannot retain the committed output file."))};
    }
    file.close();
}

} // namespace studio::detail
