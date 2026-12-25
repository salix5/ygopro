#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <optional>
#include <string_view>
#include <type_traits>
#include <vector>

namespace FileUtils {

namespace detail {
template<typename CharT>
constexpr bool EqualsIgnoreCaseImpl(std::basic_string_view<CharT> a, std::basic_string_view<CharT> b) noexcept {
	if (a.size() != b.size()) {
		return false;
	}
	using UChar = std::make_unsigned_t<CharT>;
	for (size_t i = 0; i < a.size(); ++i) {
		UChar ca = static_cast<UChar>(a[i]);
		UChar cb = static_cast<UChar>(b[i]);
		if (ca >= 'A' && ca <= 'Z') {
			ca += ('a' - 'A');
		}
		if (cb >= 'A' && cb <= 'Z') {
			cb += ('a' - 'A');
		}
		if (ca != cb) {
			return false;
		}
	}
	return true;
}
}

constexpr bool EqualsIgnoreCase(std::string_view a, std::string_view b) noexcept {
	return detail::EqualsIgnoreCaseImpl(a, b);
}
constexpr bool EqualsIgnoreCase(std::wstring_view a, std::wstring_view b) noexcept {
	return detail::EqualsIgnoreCaseImpl(a, b);
}

FILE* mywfopen(const wchar_t* filename, const char* mode);
void SanitizeFilename(wchar_t* wfile);
bool IsFileExists(const std::filesystem::path& path);
bool IsDirExists(const std::filesystem::path& path);
bool IsExtension(const std::filesystem::path& filename, std::string_view extension);
bool MakeDir(const std::filesystem::path& path);
bool Rename(const std::filesystem::path& oldpath, const std::filesystem::path& newpath);
bool DeleteDir(const std::filesystem::path& path);
bool RemoveFile(const std::filesystem::path& path);
template<typename Callback>
void TraversalDir(const std::filesystem::path& path, Callback&& cb) {
	static_assert(std::is_invocable_v<Callback, const std::filesystem::path&, bool>, "Callback must be invocable with (const std::filesystem::path&, bool)");
	std::error_code ec;
	for (auto it = std::filesystem::directory_iterator(path, ec); it != std::filesystem::directory_iterator{}; it.increment(ec)) {
		cb(it->path(), it->is_directory(ec));
	}
}
[[nodiscard]] std::optional<std::vector<uint8_t>> ReadLocalFile(const std::filesystem::path& path, size_t maxSize);
[[nodiscard]] std::optional<std::vector<uint8_t>> ReadVirtualFile(const char* path, size_t maxSize);

}

#endif //FILESYSTEM_H
