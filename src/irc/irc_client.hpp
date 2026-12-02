#pragma once

#include <functional>
#include <memory>
#include <string>

namespace meow::irc {

struct Config {
    std::string host = "irc.libera.chat";
    int port = 6697;
    std::string nickname;
    std::string channel = "#meowprotocol";
    std::string account;
    std::string password;
};

class Client {
public:
    using EventHandler = std::function<void(std::string)>;

    explicit Client(EventHandler handler);
    ~Client();

    Client(const Client&) = delete;
    Client& operator=(const Client&) = delete;

    void connect(Config config);
    void sendChat(const std::string& channel, const std::string& text);
    void disconnect();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace meow::irc
