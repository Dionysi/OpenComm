#include "HttpClient.h"
#include <curl/curl.h>

namespace app
{

	HttpClient::Response HttpClient::Post(const string& url, const string& contentType, const std::vector<uint8>& body)
	{
        CURL* curl = curl_easy_init();
        Response r;
        if (!curl) { r.error = "curl_easy_init failed"; return r; }

        struct curl_slist* headers = nullptr;
        string ct = "Content-Type: " + contentType;
        headers = curl_slist_append(headers, ct.c_str());

        curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, body.data());
        curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(body.size()));
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, &WriteToVector);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &r.bytes);

        CURLcode cc = curl_easy_perform(curl);
        if (cc != CURLE_OK) r.error = curl_easy_strerror(cc);
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &r.status);

        curl_slist_free_all(headers);
        curl_easy_cleanup(curl);
        return r;
	}

	uint64 HttpClient::WriteToVector(char* p, uint64 s, uint64 n, void* u)
	{
		std::vector<uint8>* out = reinterpret_cast<std::vector<uint8>*>(u);
		uint64 total = s * n;
		out->insert(out->end(), reinterpret_cast<uint8*>(p), reinterpret_cast<uint8*>(p) + total);
		return total;
	}

}; // End of namespace app.