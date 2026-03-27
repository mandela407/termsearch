/*
 * TermSearch - Terminal Search Engine v2.0
 * Scrapes DuckDuckGo HTML search results (works for ANY query)
 * Compile: g++ -o termsearch main.cpp -lcurl -std=c++17
 */

#include <iostream>
#include <string>
#include <vector>
#include <sstream>
#include <algorithm>
#include <iomanip>
#include <curl/curl.h>

// ─────────────────────────────────────────────
//  ANSI Colors
// ─────────────────────────────────────────────
namespace Color
{
    const std::string RESET = "\033[0m";
    const std::string BOLD = "\033[1m";
    const std::string DIM = "\033[2m";
    const std::string RED = "\033[31m";
    const std::string GREEN = "\033[32m";
    const std::string YELLOW = "\033[33m";
    const std::string CYAN = "\033[36m";
    const std::string WHITE = "\033[37m";
    const std::string BRIGHT_GREEN = "\033[92m";
    const std::string BRIGHT_YELLOW = "\033[93m";
    const std::string BRIGHT_MAGENTA = "\033[95m";
    const std::string BRIGHT_CYAN = "\033[96m";
    const std::string BRIGHT_WHITE = "\033[97m";
    const std::string BRIGHT_BLUE = "\033[94m";
    const std::string BG_BLUE = "\033[44m";
    const std::string BG_BLACK = "\033[40m";
}

// ─────────────────────────────────────────────
//  Structures
// ─────────────────────────────────────────────
struct SearchResult
{
    std::string title;
    std::string url;
    std::string snippet;
};

// ─────────────────────────────────────────────
//  cURL callback
// ─────────────────────────────────────────────
static size_t WriteCallback(void *contents, size_t size, size_t nmemb, std::string *out)
{
    out->append((char *)contents, size * nmemb);
    return size * nmemb;
}

// ─────────────────────────────────────────────
//  URL Encode
// ─────────────────────────────────────────────
std::string urlEncode(const std::string &value)
{
    CURL *curl = curl_easy_init();
    if (!curl)
        return value;
    char *enc = curl_easy_escape(curl, value.c_str(), (int)value.size());
    std::string result(enc);
    curl_free(enc);
    curl_easy_cleanup(curl);
    return result;
}

// ─────────────────────────────────────────────
//  HTML entity decode
// ─────────────────────────────────────────────
std::string decodeHtmlEntities(const std::string &s)
{
    std::string r;
    r.reserve(s.size());
    for (size_t i = 0; i < s.size();)
    {
        if (s[i] == '&')
        {
            size_t semi = s.find(';', i);
            if (semi != std::string::npos)
            {
                std::string ent = s.substr(i, semi - i + 1);
                if (ent == "&amp;")
                {
                    r += '&';
                    i = semi + 1;
                    continue;
                }
                else if (ent == "&lt;")
                {
                    r += '<';
                    i = semi + 1;
                    continue;
                }
                else if (ent == "&gt;")
                {
                    r += '>';
                    i = semi + 1;
                    continue;
                }
                else if (ent == "&quot;")
                {
                    r += '"';
                    i = semi + 1;
                    continue;
                }
                else if (ent == "&#x27;")
                {
                    r += '\'';
                    i = semi + 1;
                    continue;
                }
                else if (ent == "&apos;")
                {
                    r += '\'';
                    i = semi + 1;
                    continue;
                }
                else if (ent == "&nbsp;")
                {
                    r += ' ';
                    i = semi + 1;
                    continue;
                }
                else if (ent == "&#39;")
                {
                    r += '\'';
                    i = semi + 1;
                    continue;
                }
                else if (ent.size() > 2 && ent[1] == '#')
                {
                    // numeric entity
                    try
                    {
                        int code = std::stoi(ent.substr(2, ent.size() - 3));
                        if (code >= 32 && code < 127)
                            r += (char)code;
                    }
                    catch (...)
                    {
                    }
                    i = semi + 1;
                    continue;
                }
            }
        }
        r += s[i++];
    }
    return r;
}

// ─────────────────────────────────────────────
//  Strip ALL HTML tags from a string
// ─────────────────────────────────────────────
std::string stripTags(const std::string &s)
{
    std::string r;
    bool inTag = false;
    for (char c : s)
    {
        if (c == '<')
            inTag = true;
        else if (c == '>')
            inTag = false;
        else if (!inTag)
            r += c;
    }
    return r;
}

// ─────────────────────────────────────────────
//  Extract attribute value from a tag
//  e.g. getAttribute("<a href=\"url\">", "href") -> "url"
// ─────────────────────────────────────────────
std::string getAttribute(const std::string &tag, const std::string &attr)
{
    std::string needle = attr + "=\"";
    size_t pos = tag.find(needle);
    if (pos == std::string::npos)
    {
        needle = attr + "='";
        pos = tag.find(needle);
        if (pos == std::string::npos)
            return "";
        size_t start = pos + needle.size();
        size_t end = tag.find('\'', start);
        return (end == std::string::npos) ? "" : tag.substr(start, end - start);
    }
    size_t start = pos + needle.size();
    size_t end = tag.find('"', start);
    return (end == std::string::npos) ? "" : tag.substr(start, end - start);
}

// ─────────────────────────────────────────────
//  Extract inner text between two tags
// ─────────────────────────────────────────────
std::string innerText(const std::string &html, size_t from, const std::string &closeTag)
{
    size_t end = html.find(closeTag, from);
    if (end == std::string::npos)
        end = std::min(html.size(), from + 300);
    std::string raw = html.substr(from, end - from);
    return decodeHtmlEntities(stripTags(raw));
}

// ─────────────────────────────────────────────
//  Trim whitespace
// ─────────────────────────────────────────────
std::string trim(const std::string &s)
{
    size_t a = s.find_first_not_of(" \t\n\r");
    size_t b = s.find_last_not_of(" \t\n\r");
    return (a == std::string::npos) ? "" : s.substr(a, b - a + 1);
}

// ─────────────────────────────────────────────
//  Collapse multiple spaces/newlines into one
// ─────────────────────────────────────────────
std::string collapseWhitespace(const std::string &s)
{
    std::string r;
    bool lastSpace = false;
    for (char c : s)
    {
        if (c == '\n' || c == '\r' || c == '\t')
        {
            if (!lastSpace && !r.empty())
            {
                r += ' ';
                lastSpace = true;
            }
        }
        else if (c == ' ')
        {
            if (!lastSpace && !r.empty())
            {
                r += ' ';
                lastSpace = true;
            }
        }
        else
        {
            r += c;
            lastSpace = false;
        }
    }
    return r;
}

// ─────────────────────────────────────────────
//  Decode DDG redirect URL  (/l/?uddg=<encoded>)
// ─────────────────────────────────────────────
std::string decodeDDGUrl(const std::string &href)
{
    // DDG wraps links as /l/?uddg=URL&rut=...
    // We want the real URL from uddg param
    size_t p = href.find("uddg=");
    if (p == std::string::npos)
        return href;
    size_t start = p + 5;
    size_t end = href.find('&', start);
    std::string encoded = (end == std::string::npos)
                              ? href.substr(start)
                              : href.substr(start, end - start);

    // percent-decode
    std::string result;
    for (size_t i = 0; i < encoded.size();)
    {
        if (encoded[i] == '%' && i + 2 < encoded.size())
        {
            std::string hex = encoded.substr(i + 1, 2);
            char ch = (char)std::stoi(hex, nullptr, 16);
            result += ch;
            i += 3;
        }
        else
        {
            result += encoded[i++];
        }
    }
    return result;
}

// ─────────────────────────────────────────────
//  Parse DDG HTML results
//  DDG result structure (lite version):
//    <a class="result-link" href="...">Title</a>
//    <td class="result-snippet">Snippet text</td>
// ─────────────────────────────────────────────
std::vector<SearchResult> parseDDGResults(const std::string &html)
{
    std::vector<SearchResult> results;

    size_t pos = 0;
    while (pos < html.size() && results.size() < 10)
    {
        // Find a result link — DDG lite uses <a class="result-link"
        size_t linkPos = html.find("result-link", pos);
        if (linkPos == std::string::npos)
            break;

        // Back-scan to find the opening <a
        size_t tagStart = html.rfind('<', linkPos);
        if (tagStart == std::string::npos)
        {
            pos = linkPos + 1;
            continue;
        }
        size_t tagEnd = html.find('>', tagStart);
        if (tagEnd == std::string::npos)
        {
            pos = linkPos + 1;
            continue;
        }

        std::string tag = html.substr(tagStart, tagEnd - tagStart + 1);

        // Extract href
        std::string href = getAttribute(tag, "href");
        if (href.empty())
        {
            pos = tagEnd + 1;
            continue;
        }

        // Decode DDG redirect
        std::string url = decodeDDGUrl(href);
        if (url.empty() || url[0] == '/' || url.find("duckduckgo.com") != std::string::npos)
        {
            pos = tagEnd + 1;
            continue;
        }

        // Title = inner text of <a>...</a>
        std::string title = trim(collapseWhitespace(innerText(html, tagEnd + 1, "</a>")));

        // Snippet — look for result-snippet after this link
        std::string snippet;
        size_t snipPos = html.find("result-snippet", tagEnd);
        if (snipPos != std::string::npos && snipPos < tagEnd + 2000)
        {
            size_t snipTagEnd = html.find('>', snipPos);
            if (snipTagEnd != std::string::npos)
            {
                snippet = trim(collapseWhitespace(innerText(html, snipTagEnd + 1, "</td>")));
                if (snippet.empty())
                {
                    snippet = trim(collapseWhitespace(innerText(html, snipTagEnd + 1, "</span>")));
                }
            }
        }

        if (!title.empty() && !url.empty() && url.substr(0, 4) == "http")
        {
            SearchResult r;
            r.title = title;
            r.url = url;
            r.snippet = snippet;
            results.push_back(r);
        }

        pos = tagEnd + 1;
    }
    return results;
}

// ─────────────────────────────────────────────
//  HTTP GET
// ─────────────────────────────────────────────
struct HttpResponse
{
    std::string body;
    std::string error;
    long status = 0;
};

HttpResponse httpGet(const std::string &url,
                     const std::vector<std::string> &headers = {})
{
    HttpResponse resp;
    CURL *curl = curl_easy_init();
    if (!curl)
    {
        resp.error = "curl init failed";
        return resp;
    }

    struct curl_slist *hdrs = nullptr;
    for (auto &h : headers)
        hdrs = curl_slist_append(hdrs, h.c_str());

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &resp.body);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, hdrs);
    curl_easy_setopt(curl, CURLOPT_USERAGENT,
                     "Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 "
                     "(KHTML, like Gecko) Chrome/122.0.0.0 Safari/537.36");
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 20L);
    curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
    curl_easy_setopt(curl, CURLOPT_ACCEPT_ENCODING, "");
    // Don't use cookies/sessions (keep it stateless)
    curl_easy_setopt(curl, CURLOPT_COOKIEFILE, "");

    CURLcode res = curl_easy_perform(curl);
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &resp.status);
    if (hdrs)
        curl_slist_free_all(hdrs);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK)
        resp.error = curl_easy_strerror(res);
    return resp;
}

// ─────────────────────────────────────────────
//  Main search function
//  Uses DuckDuckGo lite (lite.duckduckgo.com)
//  which returns plain HTML — easiest to parse
// ─────────────────────────────────────────────
std::vector<SearchResult> search(const std::string &query, std::string &errorOut)
{
    std::string url = "https://lite.duckduckgo.com/lite/?q=" + urlEncode(query);

    std::vector<std::string> headers = {
        "Accept: text/html,application/xhtml+xml",
        "Accept-Language: en-US,en;q=0.9",
        "Referer: https://lite.duckduckgo.com/",
        "Cache-Control: no-cache"};

    HttpResponse resp = httpGet(url, headers);

    if (!resp.error.empty())
    {
        errorOut = resp.error;
        return {};
    }
    if (resp.status != 200)
    {
        errorOut = "HTTP " + std::to_string(resp.status);
        return {};
    }
    if (resp.body.empty())
    {
        errorOut = "Empty response";
        return {};
    }

    auto results = parseDDGResults(resp.body);
    if (results.empty())
    {
        // Debug: save html for inspection
        // std::ofstream f("/tmp/ddg_debug.html"); f << resp.body;
        errorOut = ""; // not an error, just no results parsed
    }
    return results;
}

// ─────────────────────────────────────────────
//  Text wrap
// ─────────────────────────────────────────────
std::string wrapText(const std::string &text, int width, const std::string &indent = "")
{
    if (text.empty())
        return "";
    std::istringstream words(text);
    std::string word, line, result;
    int cur = (int)indent.size();
    while (words >> word)
    {
        if (cur + (int)word.size() + 1 > width && !line.empty())
        {
            result += indent + line + "\n";
            line = word;
            cur = (int)indent.size() + (int)word.size();
        }
        else
        {
            if (!line.empty())
            {
                line += " ";
                cur++;
            }
            line += word;
            cur += (int)word.size();
        }
    }
    if (!line.empty())
        result += indent + line + "\n";
    return result;
}

// ─────────────────────────────────────────────
//  UI
// ─────────────────────────────────────────────
void printSeparator(const std::string &ch = "-", int width = 80)
{
    std::cout << Color::DIM;
    for (int i = 0; i < width; i++)
        std::cout << ch;
    std::cout << Color::RESET << "\n";
}

void printHeader()
{
    std::cout << "\n"
              << Color::BRIGHT_CYAN << Color::BOLD
              << "  TermSearch - Terminal Search Engine v2.0\n"
              << Color::RESET
              << Color::DIM << "  Real web results via DuckDuckGo\n\n"
              << Color::RESET;
}

void printHelp()
{
    printSeparator("-", 70);
    std::cout << Color::BOLD << Color::BRIGHT_YELLOW << "  COMMANDS\n"
              << Color::RESET;
    printSeparator("-", 70);
    std::cout << Color::GREEN << "  <query>       " << Color::RESET << "Search the web\n";
    std::cout << Color::GREEN << "  :help         " << Color::RESET << "Show this help\n";
    std::cout << Color::GREEN << "  :clear        " << Color::RESET << "Clear the screen\n";
    std::cout << Color::GREEN << "  :history      " << Color::RESET << "Show search history\n";
    std::cout << Color::GREEN << "  :quit         " << Color::RESET << "Exit TermSearch\n";
    printSeparator("-", 70);
    std::cout << Color::DIM
              << "  Search for anything: news, definitions, facts, how-tos...\n"
              << Color::RESET;
    printSeparator("-", 70);
    std::cout << "\n";
}

void displayResults(const std::vector<SearchResult> &results, const std::string &query)
{
    const int W = 82;
    std::cout << "\n";
    printSeparator("=", W);
    std::cout << Color::BOLD << Color::BRIGHT_CYAN << "  Search: "
              << Color::BRIGHT_WHITE << query << Color::RESET << "\n";
    printSeparator("=", W);

    if (results.empty())
    {
        std::cout << "\n  " << Color::BRIGHT_YELLOW
                  << "No results found. Try rephrasing your query.\n"
                  << Color::RESET << "\n";
        printSeparator("-", W);
        std::cout << "\n";
        return;
    }

    std::cout << Color::DIM << "  Found " << results.size() << " result(s)\n"
              << Color::RESET << "\n";

    int num = 1;
    for (const auto &r : results)
    {
        // Number + Title
        std::cout << "  " << Color::BG_BLUE << Color::BRIGHT_WHITE << Color::BOLD
                  << " " << std::setw(2) << num++ << " "
                  << Color::RESET << "  ";
        std::cout << Color::BOLD << Color::BRIGHT_WHITE;
        std::string title = r.title.substr(0, std::min(r.title.size(), (size_t)(W - 8)));
        std::cout << title << Color::RESET << "\n";

        // URL (in green, like real search engines)
        if (!r.url.empty())
        {
            std::string dispUrl = r.url;
            // strip https:// for display
            if (dispUrl.substr(0, 8) == "https://")
                dispUrl = dispUrl.substr(8);
            else if (dispUrl.substr(0, 7) == "http://")
                dispUrl = dispUrl.substr(7);
            // truncate
            if (dispUrl.size() > (size_t)(W - 8))
                dispUrl = dispUrl.substr(0, W - 11) + "...";
            std::cout << "       " << Color::BRIGHT_GREEN << dispUrl << Color::RESET << "\n";
        }

        // Snippet
        if (!r.snippet.empty())
        {
            std::cout << Color::WHITE
                      << wrapText(r.snippet, W - 8, "       ")
                      << Color::RESET;
        }

        // Full URL faint
        if (!r.url.empty())
        {
            std::string fu = r.url.substr(0, std::min(r.url.size(), (size_t)(W - 10)));
            if (r.url.size() > (size_t)(W - 10))
                fu += "...";
            std::cout << "       " << Color::DIM << Color::CYAN << fu
                      << Color::RESET << "\n";
        }

        std::cout << "\n";
        printSeparator("-", W);
        std::cout << "\n";
    }
}

void showLoading(const std::string &q)
{
    std::cout << Color::DIM << "  Searching \"" << Color::BRIGHT_WHITE
              << q << Color::DIM << "\"..." << Color::RESET << std::flush;
}
void clearLoading() { std::cout << "\r\033[K"; }

// ─────────────────────────────────────────────
//  REPL
// ─────────────────────────────────────────────
void runREPL()
{
    std::vector<std::string> history;
    printHeader();
    printHelp();

    while (true)
    {
        std::cout << Color::BOLD << Color::BRIGHT_CYAN << "TermSearch"
                  << Color::RESET << Color::DIM << " > " << Color::RESET;

        std::string input;
        if (!std::getline(std::cin, input))
            break;

        // trim
        size_t a = input.find_first_not_of(" \t");
        size_t b = input.find_last_not_of(" \t");
        if (a == std::string::npos)
            continue;
        input = input.substr(a, b - a + 1);

        if (input == ":quit" || input == ":exit" || input == ":q")
        {
            std::cout << "\n"
                      << Color::BRIGHT_CYAN << "  Goodbye!\n"
                      << Color::RESET << "\n";
            break;
        }
        if (input == ":help" || input == ":h")
        {
            printHelp();
            continue;
        }
        if (input == ":clear" || input == ":cls")
        {
            std::cout << "\033[2J\033[H";
            printHeader();
            continue;
        }
        if (input == ":history")
        {
            if (history.empty())
            {
                std::cout << Color::DIM << "  No history yet.\n"
                          << Color::RESET << "\n";
            }
            else
            {
                std::cout << "\n"
                          << Color::BOLD << Color::BRIGHT_YELLOW
                          << "  Search History:\n"
                          << Color::RESET;
                for (size_t i = 0; i < history.size(); ++i)
                    std::cout << Color::DIM << "  " << std::setw(3) << (i + 1)
                              << ".  " << Color::RESET << history[i] << "\n";
                std::cout << "\n";
            }
            continue;
        }

        history.push_back(input);
        showLoading(input);
        std::string err;
        auto results = search(input, err);
        clearLoading();

        if (!err.empty())
        {
            std::cout << "\n  " << Color::RED << Color::BOLD << "Error: "
                      << Color::RESET << Color::RED << err << Color::RESET
                      << "\n"
                      << Color::DIM << "  Check your internet connection.\n\n"
                      << Color::RESET;
            continue;
        }
        displayResults(results, input);
    }
}

// ─────────────────────────────────────────────
//  Main
// ─────────────────────────────────────────────
int main(int argc, char *argv[])
{
    curl_global_init(CURL_GLOBAL_DEFAULT);

    if (argc > 1)
    {
        std::string query;
        for (int i = 1; i < argc; ++i)
        {
            if (i > 1)
                query += " ";
            query += argv[i];
        }
        showLoading(query);
        std::string err;
        auto results = search(query, err);
        clearLoading();
        if (!err.empty())
        {
            std::cerr << "Error: " << err << "\n";
            curl_global_cleanup();
            return 1;
        }
        displayResults(results, query);
    }
    else
    {
        runREPL();
    }

    curl_global_cleanup();
    return 0;
}
