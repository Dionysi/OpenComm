#pragma once
#include "types.h"
#include <vector>

namespace app
{
	// Simple http client for making API requests to remote LLM models.
	class HttpClient
	{

	public:

		struct Response
		{
			/*
			* Response return status.
			*/
			int64 status = 0;
			/*
			* Response data.
			*/
			std::vector<uint8> bytes;
			/*
			* Error message.
			*/
			string error;
		};


		/*
		* Perform a synchronous HTTP POST request using libcurl. Sends 'body' as-is
		* with a "Content-Type: <contentType>" header and returns the raw response data.
		* No retries, no redirect handling, no proxy/cookie management.
		* Blocks until completion or failure.
		*
		* @param[in] url          Absolute target URL (HTTP or HTTPS).
		* @param[in] contentType  MIME type for the Content-Type header.
		* @param[in] body         Request payload bytes.
		* @returns                Response struct containing:
		*                         - statusCode: HTTP status code (0 if no response)
		*                         - bytes:     Full response payload
		*                         - error:     Non-empty if a transport/libcurl error occurred
		*/
		Response Post(const string& url, const string& contentType, const std::vector<uint8>& body);


	private:

		/*
		* libcurl write callback. Appends incoming data to a byte vector supplied via 'u'.
		* Treats 'u' as a pointer to std::vector<uint8> and inserts 's * n' bytes from 'p'.
		* Returns the number of bytes taken so libcurl considers the data handled.
		* No bounds checks; caller must ensure 'u' is a valid vector pointer.
		*
		* @param[in] p  Pointer to the received data chunk.
		* @param[in] s  Size of each data element (bytes).
		* @param[in] n  Number of data elements.
		* @param[in] u  User data; expected to be std::vector<uint8>*.
		* @returns      Total bytes consumed (s * n).
		*/
		static uint64 WriteToVector(char* p, uint64 s, uint64 n, void* u);
	};


}; // End of namespace app.