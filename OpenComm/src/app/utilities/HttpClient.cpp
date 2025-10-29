#include "HttpClient.h"
#include <curl/curl.h>

namespace app
{
	HttpClient::Response HttpClient::Request(const HttpClient::RequestData& request)
	{
        Response response;
        CURL* curl = curl_easy_init();
        if (!curl)
        {
            response.error = "curl_easy_init failed";
            return response;
        }

        struct curl_slist* hdrList = nullptr;
        auto addHdr = [&](const string& k, const string& v)
            {
                string line = k + ": " + v;
                hdrList = curl_slist_append(hdrList, line.c_str());
            };

        // Method and URL
        curl_easy_setopt(curl, CURLOPT_URL, request.url.c_str());
        string method = HttpMethodToString(request.method);
        if (method == "GET")
        {
            curl_easy_setopt(curl, CURLOPT_HTTPGET, 1L);
        }
        else
        {
            curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, method.c_str());
        }

        // Body + content type
        if (!request.body.empty())
        {
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, request.body.data());
            curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(request.body.size()));
        }
        if (!request.contentType.empty())
        {
            addHdr("Content-Type", request.contentType);
        }

        // Extra headers
        for (const auto& kv : request.headers)
            addHdr(kv.first, kv.second);

        // Write sinks
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, &HttpClient::WriteToVector);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response.bytes);

        curl_easy_setopt(curl, CURLOPT_HEADERFUNCTION, &HttpClient::HeaderSink);
        curl_easy_setopt(curl, CURLOPT_HEADERDATA, &response.headers);

        // Timeouts
        if (request.timeout > 0)
            curl_easy_setopt(curl, CURLOPT_TIMEOUT, static_cast<int64>(request.timeout));

        // TCP keep-alive
        curl_easy_setopt(curl, CURLOPT_TCP_KEEPALIVE, request.tcpKeepAlive ? 1L : 0L);

        // HTTP version preference (2 over TLS if possible)
        curl_easy_setopt(curl, CURLOPT_HTTP_VERSION, CURL_HTTP_VERSION_2TLS);

        // TLS verification
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, request.verifyPeer ? 1L : 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, request.verifyHost ? 2L : 0L);
        if (!request.caBundlePath.empty())
            curl_easy_setopt(curl, CURLOPT_CAINFO, request.caBundlePath.c_str());

        // Proxy
        if (!request.proxyUrl.empty())
            curl_easy_setopt(curl, CURLOPT_PROXY, request.proxyUrl.c_str());

        // Attach headers if any were set
        if (hdrList)
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, hdrList);

        // Perform
        CURLcode cc = curl_easy_perform(curl);
        if (cc != CURLE_OK)
        {
            response.error = curl_easy_strerror(cc);
        }
        long code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
        response.status = static_cast<int64>(code);

        curl_slist_free_all(hdrList);
        curl_easy_cleanup(curl);
        return response;
	}

	HttpClient::Response HttpClient::Get(const string& url, const std::vector<std::pair<string, string>>& headers, int32 timeout)
	{
        RequestData requestData;
        requestData.url = url;
        requestData.method = Method::Get;
        requestData.headers = headers;
        requestData.timeout = timeout;
        return Request(requestData);
	}

	HttpClient::Response HttpClient::Post(const string& url, const string& contentType, const std::vector<uint8>& body, const std::vector<std::pair<string, string>>& headers, int32 timeout)
	{
        RequestData requestData;
        requestData.url = url;
        requestData.method = Method::Post;
        requestData.contentType = contentType;
        requestData.body = body;
        requestData.headers = headers;
        requestData.timeout = timeout;
        return Request(requestData);
	}

    bool HttpClient::StreamSse(const RequestData& r, const std::function<void(const string& line)>& onLine)
    {
        CURL* curl = curl_easy_init();
        if (!curl) return false;

        Response tmp; // to capture status
        struct curl_slist* hdrList = nullptr;

        // Mandatory SSE Accept header
        hdrList = curl_slist_append(hdrList, "Accept: text/event-stream");
        // Optional content type
        if (!r.contentType.empty())
        {
            string ct = "Content-Type: " + r.contentType;
            hdrList = curl_slist_append(hdrList, ct.c_str());
        }
        for (const auto& kv : r.headers)
        {
            string line = kv.first + ": " + kv.second;
            hdrList = curl_slist_append(hdrList, line.c_str());
        }

        curl_easy_setopt(curl, CURLOPT_URL, r.url.c_str());
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, hdrList);
        curl_easy_setopt(curl, CURLOPT_CUSTOMREQUEST, HttpMethodToString(r.method).c_str());

        if (!r.body.empty())
        {
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, r.body.data());
            curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, static_cast<long>(r.body.size()));
        }

        // Timeouts and TLS
        if (r.timeout > 0) curl_easy_setopt(curl, CURLOPT_TIMEOUT, static_cast<long>(r.timeout));
        curl_easy_setopt(curl, CURLOPT_TCP_KEEPALIVE, r.tcpKeepAlive ? 1L : 0L);
        curl_easy_setopt(curl, CURLOPT_HTTP_VERSION, CURL_HTTP_VERSION_2TLS);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, r.verifyPeer ? 1L : 0L);
        curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, r.verifyHost ? 2L : 0L);
        if (!r.caBundlePath.empty()) curl_easy_setopt(curl, CURLOPT_CAINFO, r.caBundlePath.c_str());
        if (!r.proxyUrl.empty()) curl_easy_setopt(curl, CURLOPT_PROXY, r.proxyUrl.c_str());

        // Streaming sink
        SseBuffer sb;
        sb.onLine = onLine;
        curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, &SseWrite);
        curl_easy_setopt(curl, CURLOPT_WRITEDATA, &sb);

        CURLcode cc = curl_easy_perform(curl);
        long code = 0;
        curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &code);
        curl_slist_free_all(hdrList);
        curl_easy_cleanup(curl);
        return (cc == CURLE_OK) && (code == 200);
    }


    inline string HttpClient::HttpMethodToString(HttpClient::Method method)
    {
        return json(method).get<string>();
    };

    inline HttpClient::Method HttpClient::StringToHttpMethod(const string& s)
    {
        return json(s).get<Method>();
    }


    uint64 HttpClient::SseWrite(char* p, uint64 s, uint64 n, void* u)
    {
        auto* sb = reinterpret_cast<SseBuffer*>(u);
        uint64 total = s * n;
        sb->carry.append(p, total);

        uint64 pos = 0;
        while (true)
        {
            uint64 nl = sb->carry.find('\n', pos);
            if (nl == string::npos) break;
            string line = sb->carry.substr(pos, nl - pos);
            // Trim trailing '\r'
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (sb->onLine) sb->onLine(line);
            pos = nl + 1;
        }
        if (pos > 0) sb->carry.erase(0, pos);
        return total;
    }

    uint64 HttpClient::WriteToVector(char* p, uint64 s, uint64 n, void* u)
	{
		auto* out = reinterpret_cast<std::vector<uint8>*>(u);
		const uint64 total = s * n;
		out->insert(out->end(), reinterpret_cast<uint8*>(p), reinterpret_cast<uint8*>(p) + total);
		return total;
	}

	uint64 HttpClient::HeaderSink(char* p, uint64 s, uint64 n, void* u)
	{
        auto* hdrs = reinterpret_cast<std::map<string, string>*>(u);
        const uint64 total = s * n;

        // Header lines are "Key: Value\r\n" or status line; ignore status line
        const char* begin = p;
        const char* end = p + total;

        // Find CRLF; libcurl may call with full line
        const char* cr = static_cast<const char*>(memchr(begin, '\r', total));
        if (!cr) return total;

        const uint64 lineLen = static_cast<uint64>(cr - begin);
        if (lineLen == 0) return total; // empty line between headers and body

        const char* colon = static_cast<const char*>(memchr(begin, ':', lineLen));
        if (!colon) return total; // status line or malformed

        string key(begin, colon);
        string value(colon + 1, begin + lineLen);

        // Trim spaces from value
        auto ltrim = [](string& s)
            {
                uint64 i = 0;
                while (i < s.size() && (s[i] == ' ' || s[i] == '\t')) ++i;
                s.erase(0, i);
            };
        auto rtrim = [](string& s)
            {
                while (!s.empty() && (s.back() == ' ' || s.back() == '\t')) s.pop_back();
            };

        ltrim(value);
        rtrim(value);
        ToLowerInPlace(key);
        (*hdrs)[key] = value;
        return total;
	}

    inline void HttpClient::ToLowerInPlace(string& s)
    {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    }

}; // End of namespace app.