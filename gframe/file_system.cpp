#include <cwchar>
#include "file_system.h"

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
}
