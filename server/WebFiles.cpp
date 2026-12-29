#include "server/WebFiles.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <fstream>
#include <system_error>
#include <utility>

namespace quiz
{
	namespace
	{
		constexpr std::string_view kFirstPage = "index.html";

		constexpr std::string_view kOtherContentType = "application/octet-stream";
		constexpr std::array<std::pair<std::string_view, std::string_view>, 4> kContentTypes{{
			{".html", "text/html; charset=utf-8"},
			{".js", "text/javascript"},
			{".wasm", "application/wasm"},
			{".svg", "image/svg+xml"},
		}};

		[[nodiscard]] std::string_view ContentType(const std::filesystem::path& file)
		{
			const std::string extension = file.extension().string();
			const auto found = std::ranges::find(kContentTypes, extension, &std::pair<std::string_view, std::string_view>::first);
			return found != kContentTypes.end() ? found->second : kOtherContentType;
		}
	}

	std::expected<WebFiles, std::string> WebFiles::Load(const std::filesystem::path& folder)
	{
		if (std::error_code ignored; !std::filesystem::is_regular_file(folder / kFirstPage, ignored))
		{
			return std::unexpected(std::format("there is no web client in {}", folder.string()));
		}

		WebFiles files;
		std::error_code error;
		for (std::filesystem::directory_iterator entry(folder, error), end; !error && entry != end; entry.increment(error))
		{
			if (std::error_code ignored; !entry->is_regular_file(ignored))
			{
				continue;
			}
			// In one go, as the program has tens of megabytes.
			std::ifstream stream(entry->path(), std::ios::binary | std::ios::ate);
			std::string contents(stream ? static_cast<std::size_t>(stream.tellg()) : 0, '\0');
			stream.seekg(0);
			if (!stream.read(contents.data(), static_cast<std::streamsize>(contents.size())))
			{
				return std::unexpected(std::format("cannot read {}", entry->path().string()));
			}
			std::string tag = std::format("\"{:x}-{:x}\"", contents.size(), std::hash<std::string>()(contents));
			files.m_files.emplace(entry->path().filename().string(),
				File{
					.contentType = std::string(ContentType(entry->path())),
					.contents = std::move(contents),
					.tag = std::move(tag),
				});
		}
		if (error)
		{
			return std::unexpected(std::format("cannot read {}: {}", folder.string(), error.message()));
		}
		return files;
	}

	const WebFiles::File* WebFiles::Find(std::string_view target) const
	{
		if (!target.starts_with('/'))
		{
			return nullptr;
		}
		target.remove_prefix(1);
		target = target.substr(0, target.find('?'));
		const auto file = m_files.find(target.empty() ? kFirstPage : target);
		return file == m_files.end() ? nullptr : &file->second;
	}
}
