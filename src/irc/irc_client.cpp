#include "irc/irc_client.hpp"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#define SECURITY_WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <security.h>
#include <schannel.h>
#include <sspi.h>
#include <wincrypt.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <random>
#include <string>
#include <thread>
#include <vector>

namespace meow::irc {
namespace {

std::string jsonEscape(const std::string& value) {
    std::string out;
    out.reserve(value.size() + 8);
    for (unsigned char c : value) {
        switch (c) {
            case '"': out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b"; break;
            case '\f': out += "\\f"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (c < 0x20) {
                    constexpr char hex[] = "0123456789abcdef";
                    out += "\\u00";
                    out += hex[c >> 4];
                    out += hex[c & 15];
                } else {
                    out += static_cast<char>(c);
                }
        }
    }
    return out;
}

std::string base64(const std::string& input) {
    static constexpr char table[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(((input.size() + 2) / 3) * 4);
    size_t i = 0;
    while (i + 2 < input.size()) {
        const uint32_t n = (static_cast<unsigned char>(input[i]) << 16) |
                           (static_cast<unsigned char>(input[i + 1]) << 8) |
                           static_cast<unsigned char>(input[i + 2]);
        out += table[(n >> 18) & 63];
        out += table[(n >> 12) & 63];
        out += table[(n >> 6) & 63];
        out += table[n & 63];
        i += 3;
    }
    if (i < input.size()) {
        uint32_t n = static_cast<unsigned char>(input[i]) << 16;
        const bool two = i + 1 < input.size();
        if (two) n |= static_cast<unsigned char>(input[i + 1]) << 8;
        out += table[(n >> 18) & 63];
        out += table[(n >> 12) & 63];
        out += two ? table[(n >> 6) & 63] : '=';
        out += '=';
    }
    return out;
}

std::string trimCrLf(std::string value) {
    while (!value.empty() && (value.back() == '\r' || value.back() == '\n')) value.pop_back();
    return value;
}

std::string lowerAscii(std::string value) {
    for (char& c : value) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return value;
}

std::string randomSuffix() {
    static thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<int> dist(10, 99);
    return std::to_string(dist(rng));
}

}  // namespace

struct Client::Impl {
    explicit Impl(EventHandler handler) : emit(std::move(handler)) {
        WSADATA data{};
        WSAStartup(MAKEWORD(2, 2), &data);
    }

    ~Impl() {
        disconnect();
        if (clientCert) { CertFreeCertificateContext(clientCert); clientCert = nullptr; }
        WSACleanup();
    }

    void resetTls() {
        if (context.dwLower || context.dwUpper) DeleteSecurityContext(&context);
        context = {};
        if (credential.dwLower || credential.dwUpper) FreeCredentialsHandle(&credential);
        credential = {};
        sizes = {};
        encrypted.clear();
    }

    void connect(Config value) {
        disconnect();
        resetTls();
        tlsError.clear();
        capEnded = false;
        config = std::move(value);
        if (config.channel.empty() || config.channel.front() != '#') config.channel = "#" + config.channel;
        if (config.nickname.empty()) config.nickname = "meow-" + randomSuffix() + randomSuffix();
        config.nickname = sanitizeNick(config.nickname);
        running = true;
        worker = std::thread([this] { run(); });
    }

    void sendChat(const std::string& channel, const std::string& text) {
        if (!running) {
            eventStatus("error", "尚未连接 Libera");
            return;
        }
        std::string clean = text;
        clean.erase(std::remove(clean.begin(), clean.end(), '\r'), clean.end());
        clean.erase(std::remove(clean.begin(), clean.end(), '\n'), clean.end());
        if (clean.empty()) return;
        while (clean.size() > 390) clean.pop_back();
        std::lock_guard lock(outboxMutex);
        outbox.push_back("PRIVMSG " + (channel.empty() ? config.channel : channel) + " :" + clean);
    }

    void disconnect() {
        running = false;
        closeSocket();
        if (worker.joinable() && worker.get_id() != std::this_thread::get_id()) worker.join();
        resetTls();
        config.password.clear();
    }

    static std::string sanitizeNick(std::string nick) {
        std::string out;
        for (char c : nick) {
            const bool ok = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
                            (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '[' ||
                            c == ']' || c == '\\' || c == '`' || c == '^' || c == '{' || c == '}';
            if (ok && out.size() < 20) out += c;
        }
        return out.empty() ? "meow-" + randomSuffix() : out;
    }

    void eventStatus(const std::string& status, const std::string& detail) {
        if (!emit) return;
        emit("{\"type\":\"irc.status\",\"status\":\"" + jsonEscape(status) +
             "\",\"detail\":\"" + jsonEscape(detail) + "\"}");
    }

    void eventMessage(const std::string& nickname, const std::string& channel, const std::string& text) {
        if (!emit) return;
        emit("{\"type\":\"irc.message\",\"channel\":\"" + jsonEscape(channel) +
             "\",\"nickname\":\"" + jsonEscape(nickname) + "\",\"text\":\"" + jsonEscape(text) + "\"}");
    }

    void eventNotice(const std::string& text) {
        if (!emit) return;
        emit("{\"type\":\"irc.notice\",\"text\":\"" + jsonEscape(text) + "\"}");
    }

    void eventUsers(const std::string& channel, const std::vector<std::string>& users) {
        if (!emit) return;
        std::string list;
        for (const auto& user : users) {
            if (!list.empty()) list += ',';
            list += "\"" + jsonEscape(user) + "\"";
        }
        emit("{\"type\":\"irc.users\",\"channel\":\"" + jsonEscape(channel) +
             "\",\"users\":[" + list + "],\"count\":" + std::to_string(users.size()) + "}");
    }

    bool openTcp() {
        addrinfo hints{};
        hints.ai_family = AF_UNSPEC;
        hints.ai_socktype = SOCK_STREAM;
        hints.ai_protocol = IPPROTO_TCP;
        addrinfo* result = nullptr;
        const std::string port = std::to_string(config.port);
        if (getaddrinfo(config.host.c_str(), port.c_str(), &hints, &result) != 0) return false;
        SOCKET connected = INVALID_SOCKET;
        for (addrinfo* it = result; it; it = it->ai_next) {
            SOCKET s = ::socket(it->ai_family, it->ai_socktype, it->ai_protocol);
            if (s == INVALID_SOCKET) continue;
            if (::connect(s, it->ai_addr, static_cast<int>(it->ai_addrlen)) == 0) {
                connected = s;
                break;
            }
            closesocket(s);
        }
        freeaddrinfo(result);
        if (connected == INVALID_SOCKET) return false;
        socket = connected;
        DWORD timeout = 12000;
        setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        setsockopt(socket, SOL_SOCKET, SO_SNDTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        return true;
    }

    void closeSocket() {
        if (socket != INVALID_SOCKET) {
            shutdown(socket, SD_BOTH);
            closesocket(socket);
            socket = INVALID_SOCKET;
        }
    }

    bool recvAll(char* data, size_t size) {
        size_t done = 0;
        while (done < size) {
            const int n = recv(socket, data + done, static_cast<int>(size - done), 0);
            if (n <= 0) return false;
            done += static_cast<size_t>(n);
        }
        return true;
    }

    bool sendAll(const char* data, size_t size) {
        size_t done = 0;
        while (done < size) {
            const int n = send(socket, data + done, static_cast<int>(size - done), 0);
            if (n <= 0) return false;
            done += static_cast<size_t>(n);
        }
        return true;
    }

    bool readTlsRecord(std::vector<char>& token) {
        char header[5]{};
        if (!recvAll(header, 5)) return false;
        const size_t length = (static_cast<unsigned char>(header[3]) << 8) |
                              static_cast<unsigned char>(header[4]);
        token.assign(header, header + 5);
        token.resize(5 + length);
        return length == 0 || recvAll(token.data() + 5, length);
    }

    bool verifyCertificate(const std::wstring& host) {
        PCCERT_CONTEXT cert = nullptr;
        if (QueryContextAttributesW(&context, SECPKG_ATTR_REMOTE_CERT_CONTEXT, &cert) != SEC_E_OK || !cert) {
            return false;
        }
        CERT_CHAIN_PARA chainPara{};
        chainPara.cbSize = sizeof(chainPara);
        PCCERT_CHAIN_CONTEXT chain = nullptr;
        const bool gotChain = CertGetCertificateChain(nullptr, cert, nullptr, nullptr, &chainPara, 0, nullptr,
                                                       &chain) != FALSE;
        bool valid = false;
        if (gotChain && chain) {
            SSL_EXTRA_CERT_CHAIN_POLICY_PARA extra{};
            extra.cbSize = sizeof(extra);
            extra.dwAuthType = AUTHTYPE_SERVER;
            extra.pwszServerName = const_cast<wchar_t*>(host.c_str());
            CERT_CHAIN_POLICY_PARA policy{};
            policy.cbSize = sizeof(policy);
            policy.pvExtraPolicyPara = &extra;
            CERT_CHAIN_POLICY_STATUS status{};
            status.cbSize = sizeof(status);
            valid = CertVerifyCertificateChainPolicy(CERT_CHAIN_POLICY_SSL, chain, &policy, &status) != FALSE &&
                    status.dwError == 0;
        }
        if (chain) CertFreeCertificateChain(chain);
        CertFreeCertificateContext(cert);
        return valid;
    }

    PCCERT_CONTEXT createClientCertificate() {
        CERT_NAME_BLOB subject{};
        wchar_t name[] = L"CN=Meow IRC Client";
        DWORD size = 0;
        CertStrToNameW(X509_ASN_ENCODING, name, CERT_X500_NAME_STR, nullptr, nullptr, &size, nullptr);
        std::vector<BYTE> buffer(size);
        if (!size || !CertStrToNameW(X509_ASN_ENCODING, name, CERT_X500_NAME_STR, nullptr, buffer.data(), &size, nullptr)) return nullptr;
        subject.cbData = size;
        subject.pbData = buffer.data();
        return CertCreateSelfSignCertificate(0, &subject, 0, nullptr, nullptr, nullptr, nullptr, nullptr);
    }

    bool tlsHandshake(const std::wstring& host) {
        auto fail=[&](const char* stage, long code){char text[96]{};std::snprintf(text,sizeof(text),"%s 0x%08lx",stage,static_cast<unsigned long>(code));tlsError=text;return false;};
        if (!clientCert) clientCert = createClientCertificate();
        if (!clientCert) return fail("client certificate", GetLastError());
        SCHANNEL_CRED credentials{};
        credentials.dwVersion = SCHANNEL_CRED_VERSION;
        credentials.cCreds = 1;
        credentials.paCred = &clientCert;
        credentials.grbitEnabledProtocols = SP_PROT_TLS1_2_CLIENT;
        credentials.dwFlags = SCH_CRED_AUTO_CRED_VALIDATION;
        TimeStamp expiry{};
        const SECURITY_STATUS acquire = AcquireCredentialsHandleW(nullptr, const_cast<wchar_t*>(UNISP_NAME_W),
                                                                   SECPKG_CRED_OUTBOUND, nullptr, &credentials,
                                                                   nullptr, nullptr, &credential, &expiry);
        if (acquire != SEC_E_OK) return fail("AcquireCredentialsHandle", acquire);
        bool contextReady = false;
        bool done = false;
        std::vector<char> input;
        for (int attempt = 0; attempt < 10 && !done; ++attempt) {
            SecBuffer outBuffer{0, SECBUFFER_TOKEN, nullptr};
            SecBufferDesc outDesc{SECBUFFER_VERSION, 1, &outBuffer};
            DWORD flags = ISC_REQ_ALLOCATE_MEMORY | ISC_REQ_STREAM | ISC_REQ_EXTENDED_ERROR;
            SecBuffer inBuffer{static_cast<unsigned long>(input.size()), SECBUFFER_TOKEN,
                               input.empty() ? nullptr : input.data()};
            SecBufferDesc inDesc{SECBUFFER_VERSION, 1, &inBuffer};
            DWORD outFlags = 0;
            const SECURITY_STATUS status = InitializeSecurityContextW(
                &credential, contextReady ? &context : nullptr, const_cast<wchar_t*>(host.c_str()), flags, 0,
                SECURITY_NATIVE_DREP, input.empty() ? nullptr : &inDesc, 0,
                contextReady ? nullptr : &context, &outDesc, &outFlags, &expiry);
            contextReady = true;
            if (outBuffer.cbBuffer && outBuffer.pvBuffer) {
                if (!sendAll(static_cast<const char*>(outBuffer.pvBuffer), outBuffer.cbBuffer)) {
                    FreeContextBuffer(outBuffer.pvBuffer);
                    return fail("TLS send", WSAGetLastError());
                }
                FreeContextBuffer(outBuffer.pvBuffer);
            }
            input.clear();
            if (status == SEC_E_OK) {
                done = true;
                break;
            }
            if (status == SEC_I_INCOMPLETE_CREDENTIALS) { input.clear(); continue; }
            if (status != SEC_I_CONTINUE_NEEDED) return fail("InitializeSecurityContext", status);
            if (!readTlsRecord(input) || input.empty()) return fail("TLS record read", WSAGetLastError());
        }
        if (!done) return fail("TLS handshake", SEC_E_INTERNAL_ERROR);
        if (!verifyCertificate(host)) return fail("certificate validation", SEC_E_CERT_UNKNOWN);
        SecPkgContext_StreamSizes streamSizes{};
        const SECURITY_STATUS stream=QueryContextAttributesW(&context, SECPKG_ATTR_STREAM_SIZES, &streamSizes);
        if (stream != SEC_E_OK) return fail("QueryContextAttributes", stream);
        sizes = streamSizes;
        return true;
    }

    bool tlsSend(const std::string& data) {
        if (!sizes.cbHeader || !sizes.cbTrailer) return false;
        std::vector<char> buffer(static_cast<size_t>(sizes.cbHeader) + data.size() + sizes.cbTrailer);
        SecBuffer buffers[3]{};
        buffers[0].BufferType = SECBUFFER_STREAM_HEADER;
        buffers[0].cbBuffer = sizes.cbHeader;
        buffers[0].pvBuffer = buffer.data();
        buffers[1].BufferType = SECBUFFER_DATA;
        buffers[1].cbBuffer = static_cast<unsigned long>(data.size());
        buffers[1].pvBuffer = buffer.data() + sizes.cbHeader;
        std::copy(data.begin(), data.end(), static_cast<char*>(buffers[1].pvBuffer));
        buffers[2].BufferType = SECBUFFER_STREAM_TRAILER;
        buffers[2].cbBuffer = sizes.cbTrailer;
        buffers[2].pvBuffer = buffer.data() + sizes.cbHeader + data.size();
        SecBufferDesc desc{SECBUFFER_VERSION, 3, buffers};
        if (EncryptMessage(&context, 0, &desc, 0) != SEC_E_OK) return false;
        const size_t total = static_cast<size_t>(buffers[0].cbBuffer) + buffers[1].cbBuffer + buffers[2].cbBuffer;
        return sendAll(buffer.data(), total);
    }

    int tlsRead(std::string& plain) {
        for (;;) {
            if (!encrypted.empty()) {
                std::vector<char> copy = encrypted;
                SecBuffer buffers[4]{};
                buffers[0].BufferType = SECBUFFER_DATA;
                buffers[0].cbBuffer = static_cast<unsigned long>(copy.size());
                buffers[0].pvBuffer = copy.data();
                for (int i = 1; i < 4; ++i) {
                    buffers[i].BufferType = SECBUFFER_EMPTY;
                    buffers[i].cbBuffer = 0;
                    buffers[i].pvBuffer = nullptr;
                }
                SecBufferDesc desc{SECBUFFER_VERSION, 4, buffers};
                const SECURITY_STATUS status = DecryptMessage(&context, &desc, 0, nullptr);
                if (status == SEC_E_INCOMPLETE_MESSAGE) {
                    // Need more bytes.
                } else if (status == SEC_E_OK) {
                    size_t extra = 0;
                    for (const auto& b : buffers) {
                        if (b.BufferType == SECBUFFER_DATA && b.cbBuffer) {
                            plain.append(static_cast<const char*>(b.pvBuffer), b.cbBuffer);
                        } else if (b.BufferType == SECBUFFER_EXTRA) {
                            extra = b.cbBuffer;
                        }
                    }
                    if (extra) encrypted.erase(encrypted.begin(), encrypted.end() - static_cast<std::ptrdiff_t>(extra));
                    else encrypted.clear();
                    return 1;
                } else if (status == SEC_I_CONTEXT_EXPIRED) {
                    return -1;
                } else {
                    return -1;
                }
            }
            char buffer[16384];
            const int count = recv(socket, buffer, sizeof(buffer), 0);
            if (count == 0) return -1;
            if (count == SOCKET_ERROR) {
                const int error = WSAGetLastError();
                if (error == WSAETIMEDOUT || error == WSAEWOULDBLOCK) return 0;
                return -1;
            }
            encrypted.insert(encrypted.end(), buffer, buffer + count);
        }
    }

    void sendRaw(const std::string& line) {
        if (socket == INVALID_SOCKET) return;
        std::string clean = trimCrLf(line);
        if (clean.size() > 510) clean.resize(510);
        tlsSend(clean + "\r\n");
    }

    void queueSasl(const std::string& payload) {
        for (size_t offset = 0; offset < payload.size(); offset += 400) {
            sendRaw("AUTHENTICATE " + payload.substr(offset, 400));
        }
        if (payload.empty() || payload.size() % 400 == 0) sendRaw("AUTHENTICATE +");
    }

    std::string prefixNick(const std::string& line) {
        if (line.empty() || line.front() != ':') return {};
        const auto bang = line.find('!');
        return bang == std::string::npos ? std::string{} : line.substr(1, bang - 1);
    }

    void handleLine(std::string line) {
        line = trimCrLf(std::move(line));
        if (line.empty()) return;
        if (line.rfind("PING ", 0) == 0) {
            sendRaw("PONG " + line.substr(5));
            return;
        }
        const std::string lower = lowerAscii(line);
        if (line.find(" 001 ") != std::string::npos) {
            if (!capEnded) {
                sendRaw("CAP END");
                capEnded = true;
            }
            eventStatus("connected", "已连接 Libera");
            sendRaw("JOIN " + config.channel);
            return;
        }
        if (line.find(" 433 ") != std::string::npos) {
            nick = sanitizeNick(config.nickname + randomSuffix());
            config.nickname = nick;
            sendRaw("NICK " + nick);
            return;
        }
        if (line.rfind("ERROR ", 0) == 0) {
            eventStatus("error", trimCrLf(line.substr(6)));
            running = false;
            return;
        }
        if (line.find(" CAP ") != std::string::npos) {
            if (line.find(" LS ") != std::string::npos) {
                if (!config.account.empty() && !config.password.empty() && lower.find("sasl") != std::string::npos) {
                    sendRaw("CAP REQ :sasl");
                } else {
                    sendRaw("CAP END");
                    capEnded = true;
                    if (!config.account.empty() && lower.find("sasl") == std::string::npos) {
                        eventStatus("error", "服务器未声明 SASL 支持");
                    }
                }
            } else if (line.find(" ACK ") != std::string::npos && lower.find("sasl") != std::string::npos) {
                sendRaw("AUTHENTICATE PLAIN");
            }
            return;
        }
        if (line.rfind("AUTHENTICATE ", 0) == 0) {
            if (line.size() > 13 && line[13] == '+') {
                queueSasl(base64(std::string(1, '\0') + config.account + std::string(1, '\0') + config.password));
            }
            return;
        }
        if (line.find(" 903 ") != std::string::npos) {
            sendRaw("CAP END");
            capEnded = true;
            eventStatus("connected", "SASL 认证成功");
            return;
        }
        if (line.find(" 904 ") != std::string::npos || line.find(" 905 ") != std::string::npos ||
            line.find(" 906 ") != std::string::npos) {
            eventStatus("error", "SASL 认证失败，请检查账号和密码");
            sendRaw("CAP END");
            capEnded = true;
            return;
        }
        if (line.find(" PRIVMSG ") != std::string::npos) {
            const auto begin = line.find(" PRIVMSG ");
            const auto targetStart = begin + 9;
            const auto targetEnd = line.find(' ', targetStart);
            if (targetEnd == std::string::npos) return;
            const std::string target = line.substr(targetStart, targetEnd - targetStart);
            if (target != config.channel) return;
            const auto textStart = line.find(" :", targetEnd);
            if (textStart == std::string::npos) return;
            eventMessage(prefixNick(line), target, line.substr(textStart + 2));
            return;
        }
        if (line.find(" 353 ") != std::string::npos) {
            const auto names = line.find(" :");
            if (names == std::string::npos) return;
            std::vector<std::string> users;
            std::string current;
            for (char c : line.substr(names + 2)) {
                if (c == ' ') {
                    if (!current.empty()) users.push_back(current);
                    current.clear();
                } else {
                    current += c;
                }
            }
            if (!current.empty()) users.push_back(current);
            for (auto& user : users) {
                while (!user.empty() && (user.front() == '@' || user.front() == '+' || user.front() == '%' ||
                                         user.front() == '&' || user.front() == '~')) {
                    user.erase(user.begin());
                }
            }
            eventUsers(config.channel, users);
            return;
        }
        if (line.find(" JOIN ") != std::string::npos && lower.find(config.channel) != std::string::npos) {
            if (prefixNick(line) == nick) {
                eventStatus("joined", "已加入 " + config.channel);
                sendRaw("NAMES " + config.channel);
            }
            return;
        }
        if (line.find(" NOTICE ") != std::string::npos) {
            const auto text = line.find(" :");
            if (text != std::string::npos) eventNotice(line.substr(text + 2));
            return;
        }
        if (line.find(" 421 ") != std::string::npos && !capEnded) {
            sendRaw("CAP END");
            capEnded = true;
        }
    }

    void run() {
        eventStatus("connecting", "正在连接 " + config.host + ":6697");
        if (!openTcp()) {
            eventStatus("error", "TCP 连接失败");
            running = false;
            return;
        }
        const std::wstring host(config.host.begin(), config.host.end());
        if (!tlsHandshake(host)) {
            eventStatus("error", "TLS 握手或证书校验失败：" + tlsError);
            closeSocket();
            running = false;
            return;
        }
        DWORD timeout = 300;
        setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&timeout), sizeof(timeout));
        eventStatus("tls", "TLS 已连接，正在注册");
        sendRaw("CAP LS 302");
        nick = sanitizeNick(config.nickname);
        sendRaw("NICK " + nick);
        sendRaw("USER " + nick + " 0 * :Meow Protocol");
        std::string buffer;
        while (running) {
            {
                std::vector<std::string> pending;
                {
                    std::lock_guard lock(outboxMutex);
                    pending.swap(outbox);
                }
                for (const auto& line : pending) sendRaw(line);
            }
            std::string plain;
            const int result = tlsRead(plain);
            if (result < 0) break;
            if (result == 0) continue;
            buffer += plain;
            for (;;) {
                const auto end = buffer.find("\r\n");
                if (end == std::string::npos) break;
                std::string line = buffer.substr(0, end);
                buffer.erase(0, end + 2);
                handleLine(std::move(line));
            }
        }
        closeSocket();
        running = false;
        eventStatus("disconnected", "已断开 Libera");
    }

    EventHandler emit;
    Config config;
    std::thread worker;
    std::atomic<bool> running{false};
    SOCKET socket = INVALID_SOCKET;
    CredHandle credential{};
    CtxtHandle context{};
    SecPkgContext_StreamSizes sizes{};
    std::vector<char> encrypted;
    std::mutex outboxMutex;
    std::vector<std::string> outbox;
    std::string nick;
    std::string tlsError;
    PCCERT_CONTEXT clientCert = nullptr;
    bool capEnded = false;
};

Client::Client(EventHandler handler) : impl_(std::make_unique<Impl>(std::move(handler))) {}
Client::~Client() = default;

void Client::connect(Config config) { impl_->connect(std::move(config)); }
void Client::sendChat(const std::string& channel, const std::string& text) { impl_->sendChat(channel, text); }
void Client::disconnect() { impl_->disconnect(); }

}  // namespace meow::irc
