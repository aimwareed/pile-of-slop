#include "lib_http.hpp"
#include "context.hpp"
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/processmodule.hpp"
#include "../aw-core-x86/thread.hpp"
#include <cstdlib>
#include <cstring>
#include <lua.hpp>

namespace aw::lua {
HttpUrlParser::HttpUrlParser(const char* url) : secure(std::string_view(url).starts_with("https")) {
    const char* authority = std::strchr(url, ':');
    if (authority) {
        ++authority;
        while (*authority == '/') ++authority;
    } else {
        authority = url;
    }
    const char* slash = std::strchr(authority, '/');
    const char* colon = std::strchr(authority, ':');
    if (colon && slash && colon < slash) {
        port = static_cast<unsigned short>(std::atoi(colon + 1));
        host.assign(authority, colon);
    } else {
        port = secure ? 443 : 80;
    }
    if (slash) {
        if (host.empty()) host.assign(authority, slash);
        path = slash;
    } else if (host.empty()) host = authority;
}
HttpUrlParser::~HttpUrlParser() = default;

bool LibHttp::InitAPI() {
    if (openRequest) return true;
    auto module = GetModuleBase(0xc7f465f7, false, false); // wininet.dll
    if (!module) return false;
    openRequest = reinterpret_cast<decltype(openRequest)>(GetModuleExport(module, 0x447d086b, true));
    sendRequest = reinterpret_cast<decltype(sendRequest)>(GetModuleExport(module, 0xff00b1f6, true));
    openSession = reinterpret_cast<decltype(openSession)>(GetModuleExport(module, 0xda16a83d, true));
    connect = reinterpret_cast<decltype(connect)>(GetModuleExport(module, 0xc24fa5f4, true));
    read = reinterpret_cast<decltype(read)>(GetModuleExport(module, 0x6cc098f5, true));
    close = reinterpret_cast<decltype(close)>(GetModuleExport(module, 0xe5191d24, true));
    return true;
}

std::vector<unsigned char> LibHttp::GetInternal(const HttpUrlParser& url) {
    static constexpr char userAgent[] =
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko)"
        " Chrome/71.0.3578.98 Safari/537.36";
    using Handle = std::unique_ptr<void, decltype(close)>;
    Handle session(openSession(userAgent, INTERNET_OPEN_TYPE_DIRECT, nullptr, nullptr, 0), close);
    if (!session) return {};
    Handle connection(connect(session.get(), url.host.c_str(), url.port, nullptr, nullptr,
                              INTERNET_SERVICE_HTTP, 0, 0), close);
    if (!connection) return {};
    DWORD flags = INTERNET_FLAG_NO_CACHE_WRITE;
    if (url.secure) flags |= INTERNET_FLAG_SECURE;
    Handle request(openRequest(connection.get(), "GET", url.path.c_str(), "HTTP/1.1",
                               nullptr, nullptr, flags, 0), close);
    if (!request || !sendRequest(request.get(), nullptr, 0, nullptr, 0)) return {};

    std::vector<unsigned char> result;
    auto buffer = std::make_unique<unsigned char[]>(65536);
    DWORD count;
    while (read(request.get(), buffer.get(), 65536, &count) && count)
        result.insert(result.end(), buffer.get(), buffer.get() + count);
    return result;
}

void LibHttp::Init(Context* owner) {
    LibraryBase::Init(owner);
    BeginTable("http");
    AddCFunction("Get", BindThunk<&LibHttp::LuaGet>);
    EndTable();
}

void LibHttp::LuaGet(State& state) {
    if (!context->permissions.internet || state.GetArgCount() < 1) return;
    const std::string url(state.GetString(1));
    if (url.empty()) return;
    if (state.GetArgCount() >= 2) {
        AsyncGet(url.c_str(), std::make_unique<Reference>(state.L(), 2));
        return;
    }
    if (!InitAPI()) return;
    HttpUrlParser parsed(url.c_str());
    std::vector<unsigned char> bytes;
    if (static_cast<ModuleSystem*>(context->mgr)->GetInitThreadId() == ThreadCurrentId()) {
        InjectionThreadHackInfo request{this, &bytes, &parsed};
        std::thread fetch(&LibHttp::InjectionThreadHack, &request);
        while (!request.complete.load(std::memory_order_acquire)) ThreadSleep(15);
        fetch.join();
    } else {
        bytes = GetInternal(parsed);
    }
    if (!bytes.empty()) state.PushString({reinterpret_cast<const char*>(bytes.data()), bytes.size()});
}

void LibHttp::AsyncGet(const char* url, std::unique_ptr<Reference> callback) {
    if (!InitAPI()) return;
    auto request = std::make_unique<HttpRequest>(HttpRequest{HttpUrlParser(url), std::move(callback)});
    MutexLock lock(queueMutex);
    if (!worker.joinable()) worker = std::thread(&LibHttp::AsyncThreadFunc, this);
    requests.push_back(std::move(request));
}

void LibHttp::InjectionThreadHack(InjectionThreadHackInfo* request) {
    *request->output = request->owner->GetInternal(*request->url);
    request->complete.store(true, std::memory_order_release);
}

void LibHttp::AsyncThreadFunc(LibHttp* owner) {
    owner->AsyncThread();
}

void LibHttp::AsyncThread() {
    while (!stopping.load()) {
        std::unique_ptr<HttpRequest> request;
        {
            MutexLock lock(queueMutex);
            if (!requests.empty()) {
                request = std::move(requests.front());
                requests.pop_front();
            }
        }
        if (!request) {
            ThreadSleep(100);
            continue;
        }
        const auto bytes = GetInternal(request->url);
        // A reset can hold the Lua mutex while joining this worker.
        while (!context->mutex.TryLock()) {
            if (stopping.load()) {
                MutexLock lock(queueMutex);
                requests.push_front(std::move(request));
                return;
            }
            ThreadSleep(1);
        }
        request->callback->Push();
        if (bytes.empty()) lua_pushliteral(lua, "error");
        else lua_pushlstring(lua, reinterpret_cast<const char*>(bytes.data()), bytes.size());
        lua_pcall(lua, 1, 0, 0);
        request.reset();
        context->Unlock();
    }
}

LibHttp::~LibHttp() {
    stopping.store(true);
    if (worker.joinable()) worker.join();
}
} // namespace aw::lua
