#pragma once

#include <expected>
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <string_view>

namespace quiz
{
	// The files of the web client, read once at the start. Nothing else can be
	// asked for, whatever the request looks like.
	class WebFiles
	{
	public:
		struct File
		{
			std::string contentType;
			std::string contents;
			// Changes with the contents, so that browsers know when to download it again.
			std::string tag;
		};

		// Takes the files directly in this folder. Returns a message on an error.
		[[nodiscard]] static std::expected<WebFiles, std::string> Load(const std::filesystem::path& folder);

		// The file for the target of a request, such as "/" or "/quiz_client.js",
		// or null.
		[[nodiscard]] const File* Find(std::string_view target) const;

		[[nodiscard]] bool IsEmpty() const { return m_files.empty(); }

	private:
		std::map<std::string, File, std::less<>> m_files;
	};
}
