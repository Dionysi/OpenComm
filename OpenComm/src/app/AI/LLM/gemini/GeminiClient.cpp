#include "GeminiClient.h"
#include "OpenComm.h"
#include "app/utilities/HttpClient.h"

namespace app
{
	json GeminiClient::BuildRequest(const string& prompt)
	{
		json contents = json::array();

		// Load config from global project settings.
		const GeminiConfig& config = OpenComm::Config().geminiConfig;

		// Copy last n-turns. Assume that the user can never call
		// Prompt while the previous call to prompt did not yet finish.
		int32 hStart = std::max(0, (int32)m_TurnHistory.size() - (config.maxTurnHistory * 2));
		for (int32 i = hStart; i < m_TurnHistory.size(); i++)
		{
			contents.push_back(TurnToContent(m_TurnHistory[i]));
		}

		// Append current user turn
		contents.push_back
		(
			json
			{
				{ "role", "user"},
				{ "parts", json::array({ json{{ "text", prompt }} }) }
			}
		);

		// Generate config.
		json jcnfg =
		{
			{"temperature",      config.temperature},
			{"topP",             config.topP},
			{"topK",             config.topK},
			{"maxOutputTokens",  config.maxOutputTokens}
		};

		json body =
		{
			{"contents",          contents},
			{"generationConfig",  jcnfg}
		};

		return body;

	}

	json GeminiClient::TurnToContent(const Turn& turn)
	{
		return json
		{
			{ "role", turn.role },
			{ "parts", json::array({ json{{ "text", turn.text }} }) }
		};
	}

	void GeminiClient::CommitTurn(const string& prompt, const string& reply)
	{
		m_TurnHistory.push_back(Turn{ "user", prompt });
		m_TurnHistory.push_back(Turn{ "model", reply });

		// Double maximum turn history because we require 2 turns per prompt-response.
		int32 maxEntries = OpenComm::Config().geminiConfig.maxTurnHistory * 2;

		// Trim turns on exceeding limit.
		if (maxEntries > 0 && m_TurnHistory.size() > maxEntries)
		{
			int32 excess = m_TurnHistory.size() - maxEntries;
			m_TurnHistory.erase(m_TurnHistory.begin(), m_TurnHistory.begin() + excess);
		}
	}


	bool GeminiClient::InferenceActive()
	{
		if (m_Mutex.try_lock())
		{
			m_Mutex.unlock();
			return false;
		}

		return true;
	}

	bool GeminiClient::Prompt(string prompt, std::function<void(string, void*, bool)> callback, void* data)
	{
		if (!m_Mutex.try_lock())
		{
			core::Debug::Log("[GeminiClient::Prompt] Inference already active.");
			return false;
		}

		std::thread inference
		(

			[](GeminiClient* client, string prompt, std::function<void(string, void*, bool)> callback, void* data)
			{
				json payload = client->BuildRequest(prompt);

				const GeminiConfig& config = OpenComm::Config().geminiConfig;

				// Create Http request.
				string url = config.baseUrl + "/models/" + config.modelName + ":streamGenerateContent?alt=sse";
				string bodyStr = payload.dump();

				HttpClient::RequestData request{};
				request.url = url + "&key=" + config.apiKey; // API key via query
				request.method = HttpClient::Method::Post;
				request.contentType = "application/json";
				request.body.assign(bodyStr.begin(), bodyStr.end());
				request.timeout = config.timeoutSec;
				request.verifyPeer = true;
				request.verifyHost = true;
				request.tcpKeepAlive = true;
				request.headers =
				{
					{ "User-Agent",  config.userAgent },
					{ "Accept",      "text/event-stream" }
				};

				// Accumulate model reply as it streams.
				string accumulate{};

				bool ok = HttpClient::StreamSse(request, [&](const string& line)
					{
						// Expected: "data: {json}" or keep-alives (":" or empty).
						if (line.empty()) return;
						if (line.rfind("data:", 0) != 0) return;

						// Clear "data:" prefix.
						string jsonText = line.substr(5);
						if (!jsonText.empty() && jsonText[0] == ' ') jsonText.erase(0, 1);

						// Parse json.
						json j = json::parse(jsonText, nullptr, false);
						if (j.is_discarded()) return;

						// Extact text fragments incrementally.
						// Handle both full and incremental chunks by iterating candidates->content->parts[].text.
						if (j.contains("candidates") && j["candidates"].is_array())
						{
							for (auto& candidate : j["candidates"])
							{
								// Extract contents.
								if (!candidate.contains("content")) continue;
								auto& content = candidate["content"];

								// Extract parts.
								if (!content.contains("parts") || !content["parts"].is_array()) continue;
								auto& parts = content["parts"];

								for (auto& part : parts)
								{
									// Extract text.
									if (!part.contains("text")) continue;
									if (!part["text"].is_string()) continue;

									string delta = part["text"].get<string>();
									if (delta.empty()) continue;

									// Accumulate.
									accumulate.append(delta.begin(), delta.end());

									// Invoke callback.
									if (callback) callback(delta, data, false);
								}
							}
						}
					});

				// Commit response to turn history.
				if (ok && !accumulate.empty())
				{
					client->CommitTurn(prompt, accumulate);
				}

				client->m_Mutex.unlock();

				// Signal end of inference.
				callback("", data, true);

			}, this, prompt, callback, data
		);

		inference.detach();

		return true;

	}

	void GeminiClient::ClearChat()
	{
		m_TurnHistory.clear();
	}

	void GeminiClient::ResetChatState(std::vector<string> messages)
	{
		// Clear previous chat history.
		ClearChat();

		// If no new messages return.
		if (messages.size() == 0) return;

		// Assign messages to history.
		uint64 i = 0;
		while (i < messages.size() - 1)
		{
			// Commit turns to history.
			CommitTurn(messages[i], messages[i + 1]);

			// Increment turn counter.
			i += 2;
		}

		// We skip any last turns if there was no reply, since we assume that
		// all even-index messages correspond to user turns.
	}

}; // End of namespace app.