#include "WebServer.h"

#include <cctype>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#include <streambuf>

#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  typedef SOCKET sock_t;
  #define SOCK_INVALID INVALID_SOCKET
  #define CLOSE_SOCKET closesocket
#else
  #include <arpa/inet.h>
  #include <netinet/in.h>
  #include <sys/socket.h>
  #include <sys/time.h>
  #include <unistd.h>
  typedef int sock_t;
  #define SOCK_INVALID (-1)
  #define CLOSE_SOCKET close
#endif

namespace {

const size_t MAX_HEADER_BYTES = 16 * 1024;
const size_t MAX_BODY_BYTES   = 64 * 1024;

// ---- HajjSystem methods print progress with std::cout; hide that noise while serving the web UI.
class NullBuf : public std::streambuf {
protected:
    int overflow(int c) override { return c; }
    std::streamsize xsputn(const char*, std::streamsize n) override { return n; }
};

class SilenceOutput {
    NullBuf nullBuf;
    std::streambuf* oldOut;
    std::streambuf* oldErr;
public:
    SilenceOutput() : oldOut(std::cout.rdbuf(&nullBuf)), oldErr(std::cerr.rdbuf(&nullBuf)) {}
    ~SilenceOutput() {
        std::cout.rdbuf(oldOut);
        std::cerr.rdbuf(oldErr);
    }
};

struct HttpRequest {
    std::string method;
    std::string path;
    std::map<std::string, std::string> query;
    std::string body;
};

std::string urlDecode(const std::string& in) {
    std::string out;
    for (size_t i = 0; i < in.size(); ++i) {
        if (in[i] == '+') {
            out += ' ';
        } else if (in[i] == '%' && i + 2 < in.size() &&
                   std::isxdigit(static_cast<unsigned char>(in[i + 1])) &&
                   std::isxdigit(static_cast<unsigned char>(in[i + 2]))) {
            out += static_cast<char>(std::strtol(in.substr(i + 1, 2).c_str(), nullptr, 16));
            i += 2;
        } else {
            out += in[i];
        }
    }
    return out;
}

void parseQuery(const std::string& qs, std::map<std::string, std::string>& out) {
    size_t pos = 0;
    while (pos <= qs.size()) {
        size_t amp = qs.find('&', pos);
        std::string pair = qs.substr(pos, amp == std::string::npos ? std::string::npos : amp - pos);
        if (!pair.empty()) {
            size_t eq = pair.find('=');
            if (eq == std::string::npos) out[urlDecode(pair)] = "";
            else out[urlDecode(pair.substr(0, eq))] = urlDecode(pair.substr(eq + 1));
        }
        if (amp == std::string::npos) break;
        pos = amp + 1;
    }
}

// Parses a FLAT JSON object like {"path_id":24,"block":true,"type":"Heat stroke"}
// into key -> raw value (strings are unescaped, numbers/bools kept as text).
std::map<std::string, std::string> parseFlatJson(const std::string& body) {
    std::map<std::string, std::string> out;
    size_t i = 0, n = body.size();
    auto skipWs = [&]() { while (i < n && std::isspace(static_cast<unsigned char>(body[i]))) ++i; };
    auto readString = [&](std::string& dst) -> bool {
        if (i >= n || body[i] != '"') return false;
        ++i;
        dst.clear();
        while (i < n && body[i] != '"') {
            if (body[i] == '\\' && i + 1 < n) {
                ++i;
                switch (body[i]) {
                    case 'n': dst += '\n'; break;
                    case 't': dst += '\t'; break;
                    case 'r': dst += '\r'; break;
                    case 'u': // keep it simple: skip the 4 hex digits
                        i += 4;
                        dst += '?';
                        break;
                    default: dst += body[i]; break;
                }
            } else {
                dst += body[i];
            }
            ++i;
        }
        if (i >= n) return false;
        ++i; // closing quote
        return true;
    };

    skipWs();
    if (i >= n || body[i] != '{') return out;
    ++i;
    while (i < n) {
        skipWs();
        if (i < n && body[i] == '}') break;
        std::string key;
        if (!readString(key)) break;
        skipWs();
        if (i >= n || body[i] != ':') break;
        ++i;
        skipWs();
        std::string val;
        if (i < n && body[i] == '"') {
            if (!readString(val)) break;
        } else {
            while (i < n && body[i] != ',' && body[i] != '}' && !std::isspace(static_cast<unsigned char>(body[i]))) {
                val += body[i++];
            }
        }
        out[key] = val;
        skipWs();
        if (i < n && body[i] == ',') ++i;
    }
    return out;
}

int toInt(const std::map<std::string, std::string>& m, const std::string& key, int def) {
    auto it = m.find(key);
    if (it == m.end() || it->second.empty()) return def;
    char* end = nullptr;
    long v = std::strtol(it->second.c_str(), &end, 10);
    if (end == it->second.c_str()) return def;
    return static_cast<int>(v);
}

double toDouble(const std::map<std::string, std::string>& m, const std::string& key, double def) {
    auto it = m.find(key);
    if (it == m.end() || it->second.empty()) return def;
    char* end = nullptr;
    double v = std::strtod(it->second.c_str(), &end);
    if (end == it->second.c_str()) return def;
    return v;
}

bool toBool(const std::map<std::string, std::string>& m, const std::string& key, bool def) {
    auto it = m.find(key);
    if (it == m.end()) return def;
    return it->second == "true" || it->second == "1";
}

std::string getStr(const std::map<std::string, std::string>& m, const std::string& key) {
    auto it = m.find(key);
    return it == m.end() ? std::string() : it->second;
}

bool sendAll(sock_t s, const std::string& data) {
    size_t sent = 0;
    while (sent < data.size()) {
#ifdef _WIN32
        int n = send(s, data.data() + sent, static_cast<int>(data.size() - sent), 0);
#else
        ssize_t n = send(s, data.data() + sent, data.size() - sent, 0);
#endif
        if (n <= 0) return false;
        sent += static_cast<size_t>(n);
    }
    return true;
}

void sendResponse(sock_t s, int status, const std::string& statusText,
                  const std::string& contentType, const std::string& body) {
    std::ostringstream h;
    h << "HTTP/1.1 " << status << " " << statusText << "\r\n"
      << "Content-Type: " << contentType << "\r\n"
      << "Content-Length: " << body.size() << "\r\n"
      << "Cache-Control: no-store\r\n"
      << "X-Content-Type-Options: nosniff\r\n"
      << "Connection: close\r\n\r\n";
    sendAll(s, h.str() + body);
}

void sendJson(sock_t s, int status, const std::string& statusText, const std::string& json) {
    sendResponse(s, status, statusText, "application/json; charset=utf-8", json);
}

// Reads one HTTP request (headers + body). Returns false on malformed / oversized / timed-out input.
bool readRequest(sock_t s, HttpRequest& req) {
    std::string data;
    char buf[4096];
    size_t headerEnd = std::string::npos;
    while (headerEnd == std::string::npos) {
#ifdef _WIN32
        int n = recv(s, buf, sizeof(buf), 0);
#else
        ssize_t n = recv(s, buf, sizeof(buf), 0);
#endif
        if (n <= 0) return false;
        data.append(buf, static_cast<size_t>(n));
        if (data.size() > MAX_HEADER_BYTES + MAX_BODY_BYTES) return false;
        headerEnd = data.find("\r\n\r\n");
        if (headerEnd == std::string::npos && data.size() > MAX_HEADER_BYTES) return false;
    }

    std::string head = data.substr(0, headerEnd);
    std::istringstream hs(head);
    std::string requestLine;
    std::getline(hs, requestLine);
    std::istringstream rl(requestLine);
    std::string target, version;
    rl >> req.method >> target >> version;
    if (req.method.empty() || target.empty()) return false;

    size_t q = target.find('?');
    req.path = urlDecode(q == std::string::npos ? target : target.substr(0, q));
    if (q != std::string::npos) parseQuery(target.substr(q + 1), req.query);

    size_t contentLength = 0;
    std::string line;
    while (std::getline(hs, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        size_t colon = line.find(':');
        if (colon == std::string::npos) continue;
        std::string name;
        for (char c : line.substr(0, colon)) name += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (name == "content-length") {
            contentLength = static_cast<size_t>(std::strtoul(line.c_str() + colon + 1, nullptr, 10));
        }
    }
    if (contentLength > MAX_BODY_BYTES) return false;

    req.body = data.substr(headerEnd + 4);
    while (req.body.size() < contentLength) {
#ifdef _WIN32
        int n = recv(s, buf, sizeof(buf), 0);
#else
        ssize_t n = recv(s, buf, sizeof(buf), 0);
#endif
        if (n <= 0) return false;
        req.body.append(buf, static_cast<size_t>(n));
    }
    if (req.body.size() > contentLength) req.body.resize(contentLength);
    return true;
}

bool readFile(const std::string& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f.is_open()) return false;
    std::ostringstream ss;
    ss << f.rdbuf();
    out = ss.str();
    return true;
}

const char* NOT_FOUND_JSON  = "{\"ok\":false,\"message\":\"Unknown API endpoint.\"}";
const char* BAD_METHOD_JSON = "{\"ok\":false,\"message\":\"Method not allowed for this endpoint.\"}";

void handleRequest(sock_t client, HajjSystem& sys, const std::string& webDir) {
    HttpRequest req;
    if (!readRequest(client, req)) {
        sendJson(client, 400, "Bad Request", "{\"ok\":false,\"message\":\"Malformed or oversized request.\"}");
        return;
    }
    const bool isGet = (req.method == "GET");
    const bool isPost = (req.method == "POST");
    std::cout << "[web] " << req.method << " " << req.path << std::endl;

    // ---- Static page
    if (req.path == "/" || req.path == "/index.html") {
        if (!isGet) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        std::string html;
        if (!readFile(webDir + "/index.html", html)) {
            sendResponse(client, 404, "Not Found", "text/plain; charset=utf-8",
                         "web/index.html not found. Run the program from the project root folder.");
            return;
        }
        sendResponse(client, 200, "OK", "text/html; charset=utf-8", html);
        return;
    }
    if (req.path == "/favicon.ico") {
        sendResponse(client, 204, "No Content", "image/x-icon", "");
        return;
    }
    if (req.path.compare(0, 5, "/api/") != 0) {
        sendResponse(client, 404, "Not Found", "text/plain; charset=utf-8", "Not found.");
        return;
    }

    // ---- JSON API (all output of the HajjSystem methods is silenced; only JSON is returned)
    std::map<std::string, std::string> body;
    if (isPost) body = parseFlatJson(req.body);
    const auto& qs = req.query;
    std::string json;
    SilenceOutput quiet;

    if (req.path == "/api/state") {
        if (!isGet) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        json = sys.jsonState();
    } else if (req.path == "/api/lookup") {
        if (!isGet) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        json = sys.jsonLookupPilgrim(toInt(qs, "id", 0), getStr(qs, "passport"));
    } else if (req.path == "/api/avl-range") {
        if (!isGet) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        json = sys.jsonAgeRange(toInt(qs, "min", 0), toInt(qs, "max", 120));
    } else if (req.path == "/api/search") {
        if (!isGet) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        std::string q = getStr(qs, "q");
        json = q.empty() ? std::string("{\"total_matches\":0,\"items\":[]}") : sys.jsonSearchText(q);
    } else if (req.path == "/api/zone-roster") {
        if (!isGet) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        json = sys.jsonZoneRoster(toInt(qs, "id", -1));
    } else if (req.path == "/api/route") {
        if (!isGet) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        json = sys.jsonRoute(toInt(qs, "start", -1), toInt(qs, "target", -1),
                             toInt(qs, "amb", 0) != 0, toInt(qs, "exit", 0) != 0);
    } else if (req.path == "/api/benchmark") {
        if (!isGet) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        json = sys.jsonBenchmark(toInt(qs, "key", 2));
    } else if (req.path == "/api/block") {
        if (!isPost) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        json = sys.jsonToggleBlock(toInt(body, "path_id", -1), toBool(body, "block", true));
    } else if (req.path == "/api/congestion") {
        if (!isPost) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        json = sys.jsonSetCongestion(toInt(body, "path_id", -1), toDouble(body, "factor", 1.0));
    } else if (req.path == "/api/surge") {
        if (!isPost) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        json = sys.jsonCrowdSurge(toInt(body, "zone_id", -1));
    } else if (req.path == "/api/undo") {
        if (!isPost) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        json = sys.jsonUndo();
    } else if (req.path == "/api/gate/enqueue") {
        if (!isPost) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        json = sys.jsonGateEnqueue(toInt(body, "pilgrim_id", -1), toInt(body, "zone_id", -1));
    } else if (req.path == "/api/gate/admit") {
        if (!isPost) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        json = sys.jsonGateAdmit(toInt(body, "batch", 1));
    } else if (req.path == "/api/incident") {
        if (!isPost) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        json = sys.jsonReportIncident(toInt(body, "pilgrim_id", -1), toInt(body, "location_id", -1),
                                      getStr(body, "type"), toInt(body, "severity", 3));
    } else if (req.path == "/api/dispatch") {
        if (!isPost) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        json = sys.jsonDispatchNext();
    } else if (req.path == "/api/export") {
        if (!isPost) { sendJson(client, 405, "Method Not Allowed", BAD_METHOD_JSON); return; }
        json = sys.jsonExportReport();
    } else {
        sendJson(client, 404, "Not Found", NOT_FOUND_JSON);
        return;
    }
    sendJson(client, 200, "OK", json);
}

} // namespace

int runWebServer(HajjSystem& system, int port, const std::string& webDir) {
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        std::cerr << "[FATAL] WSAStartup failed.\n";
        return 1;
    }
#endif
    sock_t server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == SOCK_INVALID) {
        std::cerr << "[FATAL] Could not create socket.\n";
        return 1;
    }
    int yes = 1;
    setsockopt(server, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&yes), sizeof(yes));

    sockaddr_in addr;
    std::memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // localhost only
    addr.sin_port = htons(static_cast<unsigned short>(port));

    if (bind(server, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
        std::cerr << "[FATAL] Could not bind to port " << port
                  << " (is another program using it? try: hajj_system --web 8081)\n";
        CLOSE_SOCKET(server);
        return 1;
    }
    if (listen(server, 16) != 0) {
        std::cerr << "[FATAL] listen() failed.\n";
        CLOSE_SOCKET(server);
        return 1;
    }

    std::cout << "\n==================================================================\n"
              << "  Hajj Control Center (Web) is running.\n"
              << "  Open in your browser:  http://localhost:" << port << "/\n"
              << "  Press Ctrl+C to stop the server.\n"
              << "==================================================================" << std::endl;

    while (true) {
        sock_t client = accept(server, nullptr, nullptr);
        if (client == SOCK_INVALID) continue;

        // Don't let a stalled client block the single-threaded server forever
#ifdef _WIN32
        DWORD timeoutMs = 5000;
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeoutMs), sizeof(timeoutMs));
#else
        timeval tv;
        tv.tv_sec = 5;
        tv.tv_usec = 0;
        setsockopt(client, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif
        try {
            handleRequest(client, system, webDir);
        } catch (const std::exception& e) {
            sendJson(client, 500, "Internal Server Error",
                     std::string("{\"ok\":false,\"message\":\"Internal error: ") + e.what() + "\"}");
        }
        CLOSE_SOCKET(client);
    }
}
