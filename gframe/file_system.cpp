#include "file_system.h"
#include <cwchar>
#include <string>
#include <physfs.h>

namespace FileUtils {

FILE* mywfopen(const wchar_t* filename, const char* mode) {
	std::mbstate_t state{};
	const wchar_t* src = filename;
	size_t len = std::wcsrtombs(nullptr, &src, 0, &state);
	if (len == static_cast<size_t>(-1))
		return nullptr;
	std::string result(len, '\0');
	state = std::mbstate_t{};
	src = filename;
	std::wcsrtombs(result.data(), &src, len, &state);
	return std::fopen(result.c_str(), mode);
}

void SanitizeFilename(wchar_t* wfile) {
	wchar_t* cursor = wfile;
	while ((cursor = std::wcspbrk(cursor, L"<>:\"/\\|?*")) != nullptr) {
		*cursor = L'_';
		cursor++;
	}
}

bool IsFileExists(const std::filesystem::path& path) {
	std::error_code ec;
	return std::filesystem::is_regular_file(path, ec);
}

bool IsDirExists(const std::filesystem::path& path) {
	std::error_code ec;
	return std::filesystem::is_directory(path, ec);
}

bool IsExtension(const std::filesystem::path& filename, std::string_view extension) {
	if (extension.empty()) {
		return false;
	}
	return FileUtils::EqualsIgnoreCase(filename.extension().u8string(), extension);
}

bool MakeDir(const std::filesystem::path& path) {
	std::error_code ec;
	return std::filesystem::create_directory(path, ec);
}

bool Rename(const std::filesystem::path& oldpath, const std::filesystem::path& newpath) {
	std::error_code ec;
	std::filesystem::rename(oldpath, newpath, ec);
	return !ec;
}

bool DeleteDir(const std::filesystem::path& path) {
	std::error_code ec;
	std::filesystem::remove_all(path, ec);
	return !ec;
}

bool RemoveFile(const std::filesystem::path& path) {
	std::error_code ec;
	return std::filesystem::remove(path, ec);
}

std::optional<std::vector<uint8_t>> ReadLocalFile(const std::filesystem::path& path, size_t maxSize) {
	std::error_code ec;
	auto size = std::filesystem::file_size(path, ec);
	if (ec || size > maxSize) {
		return std::nullopt;
	}
	if (size == 0) {
		return std::vector<uint8_t>{};
	}
	FILE* fp = std::fopen(path.u8string().c_str(), "rb");
	if (!fp) {
		return std::nullopt;
	}
	std::vector<uint8_t> buffer(size);
	size_t readSize = std::fread(buffer.data(), 1, buffer.size(), fp);
	std::fclose(fp);
	if (readSize != buffer.size())
		return std::nullopt;
	return buffer;
}

std::optional<std::vector<uint8_t>> ReadVirtualFile(const char* path, size_t maxSize) {
	if (path[0] == 0)
		return std::nullopt;
	PHYSFS_Stat stat{};
	if (!PHYSFS_stat(path, &stat)) {
		return std::nullopt;
	}
	if (stat.filetype != PHYSFS_FILETYPE_REGULAR) {
		return std::nullopt;
	}
	if (stat.filesize < 0 || static_cast<uint64_t>(stat.filesize) > maxSize) {
		return std::nullopt;
	}
	if (stat.filesize == 0) {
		return std::vector<uint8_t>{};
	}
	PHYSFS_File* file = PHYSFS_openRead(path);
	if (!file) {
		return std::nullopt;
	}
	std::vector<uint8_t> buffer(stat.filesize);
	PHYSFS_sint64 readSize = PHYSFS_readBytes(file, buffer.data(), stat.filesize);
	if (!PHYSFS_close(file)) {
		return std::nullopt;
	}
	if (readSize != stat.filesize) {
		return std::nullopt;
	}
	return buffer;
}

}
