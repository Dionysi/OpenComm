#pragma once
#include "types.h"
#include <vector>
#include <map>

#include <nlohmann/json.hpp>
using nlohmann::json;

namespace app
{
	// Simple http client for making API requests to remote LLM models.
	class HttpClient
	{
	public:

		struct Response
		{
			/*
			* HTTP status code. 0 indicates transport failure.
			*/
			int64 status = 0;
			/*
			* Response headers.
			*/
			std::map<string, string> headers;
			/*
			* Response body.
			*/
			std::vector<uint8> bytes;
			/*
			* Error message on transport/libcurl error.
			*/
			string error;

		}; // End of struct response.

		enum class Method
		{
			Get,
			Post,
			Put,
			Patch, 
			Delete
		};


		struct RequestData
		{
			/*
			* Absolute url.
			*/
			string url;
			/*
			* Method.
			*/
			Method method;
			/*
			* Empty = no header.
			*/
			string contentType;
			/*
			* Request body.
			*/
			std::vector<uint8> body;
			/*
			* Request headers.
			*/
			std::vector<std::pair<string, string>> headers;
			/*
			* Request timeout. 0 is no timeout.
			*/
			int32 timeout = 0;
			/*
			* TLS peer verification.
			*/
			bool verifyPeer = true;
			/*
			* TLS host verification.
			*/
			bool verifyHost = true;
			/*
			* Optional CA bundle path (PEM).
			*/
			string caBundlePath;
			/*
			* Optional proxy url.
			*/
			string proxyUrl;
			/*
			* Enable tcp keel-alive.
			*/
			bool tcpKeepAlive = true;
		};

		/*
		* Make a generic http request.
		*/
		static Response Request(const RequestData& r);
		
		/*
		* Convenience wrapper for Get requests.
		*/
		static Response Get(const string& url, const std::vector<std::pair<string, string>>& headers = {}, int32 timeout = 60);

		/*
		* Convenience wrapper for Post requests.
		*/
		static Response Post(const string& url, const string& contentType, const std::vector<uint8>& body, 
			const std::vector<std::pair<string, string>>& headers = {}, int32 timeout = 60);

		/*
		* Perform a streaming HTTP(S) request using Server-Sent Events (SSE).
		* Establishes a persistent connection and continuously reads data lines
		* until the server closes the stream or a transport error occurs.
		* Each complete '\n'-terminated line received is passed to `onLine`.
		* Designed for real-time APIs such as Gemini's `streamGenerateContent`.
		*
		* Behavior:
		* - Uses libcurl in blocking mode; caller typically spawns a worker thread.
		* - Automatically adds "Accept: text/event-stream" to the request headers.
		* - Treats each received line as UTF-8 text (no binary safety guarantees).
		* - Returns false on transport failure or non-200 HTTP status.
		* - Caller must parse "data:" lines and detect stream completion.
		*
		* @param[in] r        Fully specified HTTP request (URL, method, headers, body, etc.).
		* @param[in] onLine   Callback invoked once per complete line of text from the stream.
		* @returns            True if the stream completed cleanly with HTTP 200, false otherwise.
		*/
		static bool StreamSse(const RequestData& r, const std::function<void(const string& line)>& onLine);

	private:

		struct SseBuffer
		{
			string carry;
			std::function<void(const string&)> onLine;
		};


		/*
		* Converts a HttpMethod enum type to a string.
		*/
		static inline string HttpMethodToString(Method method);
		/*
		* Converts a string to a HttpMethod enum type.
		*/
		static inline Method StringToHttpMethod(const string& s);
		/*
		* Libcurl body callback for Server-Sent Events (SSE). Accumulates incoming bytes,
		* splits on '\n', trims trailing '\r', and invokes the provided line handler for
		* each complete line. Incomplete tail bytes are retained in the carry buffer.
		*
		* Semantics:
		* - Expects `u` to be a SseBuffer* holding a string `carry` and a callback `onLine`.
		* - Processes arbitrary chunk boundaries; safe for partial lines.
		* - Emits keep-alives and empty lines unmodified; caller may filter.
		* - Thread affinity: called on the libcurl thread performing the transfer.
		*
		* @param[in] p  Pointer to received data.
		* @param[in] s  Element size in bytes.
		* @param[in] n  Element count; total bytes = s * n.
		* @param[in] u  User data; expected to be SseBuffer*.
		* @returns      Number of bytes consumed (s * n) to signal success to libcurl.
		*/
		static uint64 SseWrite(char* p, uint64 s, uint64 n, void* u);

		/*
		* libcurl write callback. Appends incoming data to a byte vector supplied via `u`.
		* Treats `u` as a pointer to std::vector<uint8> and inserts `s * n` bytes from `p`.
		* Returns the number of bytes taken so libcurl considers the data handled.
		* No bounds checks; caller must ensure `u` is a valid vector pointer.
		*
		* @param[in] p  Pointer to the received data chunk.
		* @param[in] s  Size of each data element (bytes).
		* @param[in] n  Number of data elements.
		* @param[in] u  User data; expected to be std::vector<uint8>*.
		* @returns      Total bytes consumed (s * n).
		*/
		static uint64 WriteToVector(char* p, uint64 s, uint64 n, void* u);
		/*
		* libcurl header callback. Invoked once per received header line.
		* Parses the header into a lowercase key/value pair and stores it
		* in the map pointed to by `u`. Lines that do not contain a colon
		* (e.g., HTTP status lines) are ignored.
		*
		* @param[in] p  Pointer to the received header data block.
		* @param[in] s  Size of each data element in bytes.
		* @param[in] n  Number of elements; total size is s * n.
		* @param[in] u  User data; expected to be std::map<string, string>*.
		* @returns      Number of bytes processed (s * n) to signal success.
		*/
		static uint64 HeaderSink(char* p, uint64 s, uint64 n, void* u);
		/*
		* Convert all characters in string to lowercase.
		*/
		static inline void ToLowerInPlace(string& s);

	}; // End of class HttpClient.

	NLOHMANN_JSON_SERIALIZE_ENUM(HttpClient::Method,
		{
			{HttpClient::Method::Get, "GET"},
			{HttpClient::Method::Post, "POST"},
			{HttpClient::Method::Put,  "PUT"},
			{HttpClient::Method::Patch,  "PATCH"},
			{HttpClient::Method::Delete,  "DELETE"}
		});

}; // End of namespace app.