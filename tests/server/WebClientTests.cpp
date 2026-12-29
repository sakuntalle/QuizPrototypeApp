#include "RunningServer.h"
#include "TestClient.h"
#include "server/WebFiles.h"
#include "tests/Printing.h"

#include <boost/beast/http.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <thread>

using namespace std::chrono_literals;
using quiz::WebFiles;
using Catch::Matchers::ContainsSubstring;

namespace
{
	namespace asio = boost::asio;
	namespace beast = boost::beast;
	namespace http = beast::http;

	using Request = http::request<http::empty_body>;
	using Response = http::response<http::string_body>;

	// Larger than what the system takes at once.
	const std::string kLargeFile(20'000'000, 'w');

	// A folder with a small web client, and a secret next to it.
	class WebClientFolder
	{
	public:
		WebClientFolder()
		{
			std::filesystem::create_directories(Site() / "folder");
			Write(m_folder / "secret.txt", "secret");
			Write(Site() / "folder" / "inside.txt", "secret");
			Write(Site() / "index.html", "<p>Quiz</p>");
			Write(Site() / "quiz_client.js", "play()");
			Write(Site() / "quiz_client.wasm", kLargeFile);
		}

		~WebClientFolder()
		{
			std::filesystem::remove_all(m_folder);
		}

		[[nodiscard]] std::filesystem::path Site() const { return m_folder / "site"; }

	private:
		static void Write(const std::filesystem::path& path, const std::string& contents)
		{
			std::ofstream(path, std::ios::binary) << contents;
		}

		std::filesystem::path m_folder = std::filesystem::temp_directory_path() / ("quiz-" + std::to_string(std::random_device()()));
	};

	// One connection of a browser.
	class Browser
	{
	public:
		explicit Browser(const RunningServer& server)
		{
			m_socket.connect({asio::ip::address_v4::loopback(), server.Port()});
		}

		void Send(const Request& request)
		{
			http::write(m_socket, request);
		}

		[[nodiscard]] Response Receive(http::verb method = http::verb::get)
		{
			http::response_parser<http::string_body> parser;
			parser.body_limit(2 * kLargeFile.size());
			parser.skip(method == http::verb::head);
			http::read(m_socket, m_buffer, parser);
			return parser.release();
		}

		[[nodiscard]] Response Get(const std::string& target, http::verb method = http::verb::get)
		{
			Send({method, target, 11});
			return Receive(method);
		}

		// Waits for the server to close the connection.
		[[nodiscard]] bool IsClosed()
		{
			char byte = 0;
			boost::system::error_code error;
			m_socket.read_some(asio::buffer(&byte, 1), error);
			return error.failed();
		}

	private:
		asio::io_context m_context;
		asio::ip::tcp::socket m_socket{m_context};
		beast::flat_buffer m_buffer;
	};

	class WebClientTest
	{
	protected:
		WebClientFolder folder;
		RunningServer server{{.timeouts = {.handshake = 500ms}, .webFiles = WebFiles::Load(folder.Site()).value()}};
	};
}

TEST_CASE_METHOD(WebClientTest, "The web client is sent to browsers", "[web-client]")
{
	Browser browser(server);
	const Response page = browser.Get("/");
	CHECK(page.result() == http::status::ok);
	CHECK(page[http::field::content_type] == "text/html; charset=utf-8");
	CHECK(page.body() == "<p>Quiz</p>");
	CHECK(browser.Get("/index.html?again").body() == "<p>Quiz</p>");
	CHECK(browser.Get("/quiz_client.js")[http::field::content_type] == "text/javascript");

	const Response program = browser.Get("/quiz_client.wasm");
	CHECK(program[http::field::content_type] == "application/wasm");
	CHECK(program.body() == kLargeFile);
}

TEST_CASE_METHOD(WebClientTest, "The web client shares the port with the game", "[web-client]")
{
	Browser browser(server);
	CHECK(browser.Get("/").result() == http::status::ok);
	TestClient ana(server.Port(), "Ana");
	TestClient bogdan(server.Port(), "Bogdan");
	CHECK(ana.Receive() == (quiz::protocol::ServerMessage{quiz::protocol::GameStarted{.opponents = {"Bogdan"}, .question = kQuestion.text, .options = kQuestion.options}}));
	CHECK(browser.Get("/").result() == http::status::ok);
}

TEST_CASE_METHOD(WebClientTest, "Browsers can read nothing but the web client", "[web-client]")
{
	Browser browser(server);
	for (const std::string target : {"/secret.txt", "/../secret.txt", "/%2e%2e/secret.txt", "/..\\secret.txt", "//secret.txt",
		"/folder/inside.txt", "/folder", "/.", "/..", "index.html", "*"})
	{
		const Response response = browser.Get(target);
		CAPTURE(target);
		CHECK(response.result() == http::status::not_found);
		CHECK_THAT(response.body(), !ContainsSubstring("secret"));
	}
	CHECK(browser.Get("/", http::verb::delete_).result() == http::status::method_not_allowed);
}

TEST_CASE_METHOD(WebClientTest, "The web client is not downloaded again if it is the same", "[web-client]")
{
	Browser browser(server);
	const Response first = browser.Get("/quiz_client.wasm");
	Request again{http::verb::get, "/quiz_client.wasm", 11};
	again.set(http::field::if_none_match, first[http::field::etag]);
	browser.Send(again);
	const Response second = browser.Receive();
	CHECK(second.result() == http::status::not_modified);
	CHECK(second.body() == "");

	again.set(http::field::if_none_match, browser.Get("/")[http::field::etag]);
	browser.Send(again);
	CHECK(browser.Receive().result() == http::status::ok);
}

TEST_CASE_METHOD(WebClientTest, "Only the header is sent if that is asked for", "[web-client]")
{
	Browser browser(server);
	const Response response = browser.Get("/quiz_client.wasm", http::verb::head);
	CHECK(response[http::field::content_length] == std::to_string(kLargeFile.size()));
	CHECK(response.body() == "");
	CHECK(browser.Get("/").body() == "<p>Quiz</p>");
}

TEST_CASE_METHOD(WebClientTest, "The connection is closed when the browser asks for it", "[web-client]")
{
	Browser browser(server);
	Request request{http::verb::get, "/", 11};
	request.keep_alive(false);
	browser.Send(request);
	CHECK(browser.Receive().body() == "<p>Quiz</p>");
	CHECK(browser.IsClosed());
}

TEST_CASE_METHOD(WebClientTest, "Browsers that stop reading are cut off", "[web-client]")
{
	Browser browser(server);
	browser.Send({http::verb::get, "/quiz_client.wasm", 11});
	std::this_thread::sleep_for(1500ms);
	CHECK_THROWS_AS(browser.Receive(), boost::system::system_error);
}

TEST_CASE_METHOD(WebClientTest, "Slow downloads may take longer than the timeout", "[web-client]")
{
	asio::io_context context;
	asio::ip::tcp::socket socket(context);
	socket.connect({asio::ip::address_v4::loopback(), server.Port()});
	http::write(socket, Request{http::verb::get, "/quiz_client.wasm", 11});
	const auto start = std::chrono::steady_clock::now();
	std::string received;
	std::string part(1'000'000, '\0');
	while (received.size() < kLargeFile.size())
	{
		std::this_thread::sleep_for(50ms);
		boost::system::error_code error;
		const std::size_t size = socket.read_some(asio::buffer(part), error);
		CAPTURE(received.size());
		REQUIRE_FALSE(error);
		received.append(part, 0, size);
	}
	CHECK(std::chrono::steady_clock::now() - start > 1s);
}

TEST_CASE("Stopping the server does not wait for browsers", "[web-client]")
{
	const WebClientFolder folder;
	RunningServer server({.timeouts = {.handshake = 60s}, .webFiles = WebFiles::Load(folder.Site()).value()});
	Browser idle(server);
	CHECK(idle.Get("/").result() == http::status::ok);
	Browser downloading(server);
	downloading.Send({http::verb::get, "/quiz_client.wasm", 11});

	const auto start = std::chrono::steady_clock::now();
	server.Stop();
	CHECK(std::chrono::steady_clock::now() - start < 5s);
	CHECK(idle.IsClosed());
}

TEST_CASE("The web client is optional", "[web-client]")
{
	RunningServer server;
	const Response response = Browser(server).Get("/");
	CHECK(response.result() == http::status::not_found);
	CHECK_THAT(response.body(), ContainsSubstring("without the web client"));
}

TEST_CASE("The web client has to be in the folder", "[web-client]")
{
	const WebClientFolder folder;
	CHECK_THAT(WebFiles::Load(folder.Site() / "folder").error(), ContainsSubstring("no web client in"));
	CHECK_THAT(WebFiles::Load(folder.Site() / "missing").error(), ContainsSubstring("no web client in"));
}
