#pragma once
#include "library.hpp"
#include "../aw-core-x86/mutex.hpp"
#include <windows.h>
#include <wininet.h>
#include <atomic>
#include <deque>
#include <memory>
#include <thread>
#include <vector>

namespace aw::lua {
class HttpUrlParser {
public:
    explicit HttpUrlParser(const char* url);
    ~HttpUrlParser();
    bool secure;
    std::string host, path;
    unsigned short port;
};

struct HttpRequest {
    HttpUrlParser url;
    std::unique_ptr<Reference> callback;
};

class LibHttp : public Library<LibHttp> {
public:
    ~LibHttp() override;
    void Init(Context* owner) override;
    void LuaGet(State& state);
    void AsyncGet(const char* url, std::unique_ptr<Reference> callback);
protected:
    bool InitAPI();
    std::vector<unsigned char> GetInternal(const HttpUrlParser& url);
    void AsyncThread();
    static void AsyncThreadFunc(LibHttp* owner);
    struct InjectionThreadHackInfo {
        LibHttp* owner;
        std::vector<unsigned char>* output;
        const HttpUrlParser* url;
        std::atomic<bool> complete{false};
    };
    static void InjectionThreadHack(InjectionThreadHackInfo* request);
private:
    decltype(&::HttpOpenRequestA) openRequest = nullptr;
    decltype(&::HttpSendRequestA) sendRequest = nullptr;
    decltype(&::InternetOpenA) openSession = nullptr;
    decltype(&::InternetConnectA) connect = nullptr;
    decltype(&::InternetReadFile) read = nullptr;
    decltype(&::InternetCloseHandle) close = nullptr;
    std::atomic<bool> stopping{false};
    std::thread worker;
    aw::Mutex queueMutex;
    std::deque<std::unique_ptr<HttpRequest>> requests;
};
} // namespace aw::lua
