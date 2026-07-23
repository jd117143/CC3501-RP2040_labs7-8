#include <curl/curl.h>

#include <cstdlib>
#include <iostream>
#include <string>

namespace
{
    constexpr const char* SERVER_URL = "http://api.thingspeak.com/update";
    constexpr const char* SECRET_KEY = "ZKE95ZURWV7DW8B0";

    size_t write_callback(
        void* contents,
        size_t size,
        size_t nmemb,
        void* user_data)
    {
        const size_t total_bytes = size * nmemb;
        auto* response = static_cast<std::string*>(user_data);
        response->append(static_cast<char*>(contents), total_bytes);
        return total_bytes;
    }

    std::string url_encode(CURL* curl, const std::string& text)
    {
        char* encoded = curl_easy_escape(
            curl,
            text.c_str(),
            static_cast<int>(text.length()));

        if (encoded == nullptr) {
            return {};
        }

        std::string result(encoded);
        curl_free(encoded);
        return result;
    }
}

int main(int argc, char* argv[])
{
    if (argc != 3) {
        std::cerr
            << "Usage: " << argv[0]
            << " <username> <message>\n\n"
            << "Example:\n"
            << "  " << argv[0]
            << " Cyd \"Hello from my custom client\"\n";
        return EXIT_FAILURE;
    }

    const std::string username = argv[1];
    const std::string message = argv[2];

    if (std::string(SERVER_URL) == "REPLACE_WITH_SERVER_URL" ||
        std::string(SECRET_KEY) == "REPLACE_WITH_SECRET_KEY") {
        std::cerr
            << "Error: update SERVER_URL and SECRET_KEY using the "
            << "Full Request URI captured in Wireshark.\n";
        return EXIT_FAILURE;
    }

    const CURLcode global_result = curl_global_init(CURL_GLOBAL_DEFAULT);
    if (global_result != CURLE_OK) {
        std::cerr
            << "Failed to initialise libcurl: "
            << curl_easy_strerror(global_result) << '\n';
        return EXIT_FAILURE;
    }

    CURL* curl = curl_easy_init();
    if (curl == nullptr) {
        std::cerr << "Failed to create libcurl handle.\n";
        curl_global_cleanup();
        return EXIT_FAILURE;
    }

    const std::string encoded_username = url_encode(curl, username);
    const std::string encoded_message = url_encode(curl, message);
    const std::string encoded_key = url_encode(curl, SECRET_KEY);

    if (encoded_username.empty() && !username.empty() ||
        encoded_message.empty() && !message.empty() ||
        encoded_key.empty() && std::string(SECRET_KEY).length() > 0) {
        std::cerr << "Failed to URL-encode one or more parameters.\n";
        curl_easy_cleanup(curl);
        curl_global_cleanup();
        return EXIT_FAILURE;
    }

    const std::string request_url =
        std::string(SERVER_URL) +
        "?api_key=" + encoded_key +
        "&field1=" + encoded_username +
        "&field2=" + encoded_message;

    std::string response;

    curl_easy_setopt(curl, CURLOPT_URL, request_url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT, 10L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 20L);
    curl_easy_setopt(curl, CURLOPT_USERAGENT, "CC3501-Lab8-Custom-Client/1.0");

    const CURLcode request_result = curl_easy_perform(curl);

    if (request_result != CURLE_OK) {
        std::cerr
            << "HTTP request failed: "
            << curl_easy_strerror(request_result) << '\n';

        curl_easy_cleanup(curl);
        curl_global_cleanup();
        return EXIT_FAILURE;
    }

    long status_code = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status_code);

    std::cout << "HTTP status: " << status_code << '\n';

    if (!response.empty()) {
        std::cout << "Server response:\n" << response << '\n';
    }

    curl_easy_cleanup(curl);
    curl_global_cleanup();

    if (status_code < 200 || status_code >= 300) {
        std::cerr << "The server did not return a successful HTTP status.\n";
        return EXIT_FAILURE;
    }

    std::cout << "Message request sent successfully.\n";
    return EXIT_SUCCESS;
}
