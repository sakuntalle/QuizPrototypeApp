#include "server/WebRequests.h"

#include <boost/beast/websocket.hpp>

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace asio = boost::asio;
namespace beast = boost::beast;
namespace http = beast::http;

namespace quiz
{
	namespace
	{
		constexpr auto kResult = asio::as_tuple(asio::use_awaitable);

		// Browsers send far less.
		constexpr std::uint32_t kMaxHeaderBytes = 8 * 1024;

		// How much of a file to send at once. The timeout is for each piece, so
		// that a slow browser has the time to get a large file. Without a limit,
		// Windows takes the whole file as one piece.
		constexpr std::size_t kMaxPieceBytes = 256 * 1024;

		// The body belongs to the files, which outlive every response.
		using Response = http::response<http::span_body<const char>>;

		void SetBody(Response& response, const WebRequest& request, std::string_view contentType, std::string_view body)
		{
			response.set(http::field::content_type, contentType);
			response.content_length(body.size());
			if (request.method() != http::verb::head)
			{
				response.body() = {body.data(), body.size()};
			}
		}

		[[nodiscard]] Response MakeResponse(const WebRequest& request, const WebFiles& files)
		{
			Response response;
			response.version(request.version());
			response.keep_alive(request.keep_alive());
			response.set("X-Content-Type-Options", "nosniff");

			if (request.method() != http::verb::get && request.method() != http::verb::head)
			{
				response.result(http::status::method_not_allowed);
				response.set(http::field::allow, "GET, HEAD");
				SetBody(response, request, "text/plain", "This server only sends the web client.\n");
				return response;
			}
			const WebFiles::File* const file = files.Find(request.target());
			if (!file)
			{
				response.result(http::status::not_found);
				SetBody(response, request, "text/plain", files.IsEmpty()
					? "This is a quiz server without the web client. Play with the desktop client.\n"
					: "There is nothing here.\n");
				return response;
			}

			// Browsers keep the files, but ask each time whether they are still current.
			response.set(http::field::cache_control, "no-cache");
			response.set(http::field::etag, file->tag);
			if (request[http::field::if_none_match] == file->tag)
			{
				response.result(http::status::not_modified);
				return response;
			}
			SetBody(response, request, file->contentType, file->contents);
			return response;
		}
	}

	asio::awaitable<std::optional<WebRequest>> AnswerWebRequests(
		beast::tcp_stream& stream, const WebFiles& files, std::chrono::milliseconds timeout)
	{
		beast::flat_buffer buffer;
		for (;;)
		{
			http::request_parser<http::empty_body> parser;
			parser.header_limit(kMaxHeaderBytes);
			stream.expires_after(timeout);
			const auto [readError, readSize] = co_await http::async_read(stream, buffer, parser, kResult);
			if (readError)
			{
				co_return std::nullopt;
			}
			if (beast::websocket::is_upgrade(parser.get()))
			{
				stream.expires_never();
				co_return parser.release();
			}

			Response response = MakeResponse(parser.get(), files);
			http::response_serializer<http::span_body<const char>> serializer(response);
			serializer.limit(kMaxPieceBytes);
			while (!serializer.is_done())
			{
				stream.expires_after(timeout);
				const auto [writeError, writtenSize] = co_await http::async_write_some(stream, serializer, kResult);
				if (writeError)
				{
					co_return std::nullopt;
				}
			}
			if (!response.keep_alive())
			{
				boost::system::error_code ignored;
				stream.socket().shutdown(asio::ip::tcp::socket::shutdown_send, ignored);
				co_return std::nullopt;
			}
		}
	}
}
