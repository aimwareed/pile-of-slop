#pragma once

#include <windows.h>
#include <d3d9.h>

#include <atomic>
#include <memory>
#include <string>
#include <vector>

#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/mutex.hpp"
#include "../aw-gfx-x86/texture.hpp"

namespace aw::gfx { class RenderSystem; }
namespace aw::hk { class Win32Input; }
namespace aw::ui { class Dpi; }

namespace devldr {

struct WindowOptions {
    int width = 0;
    int height = 0;
    std::wstring title;
    std::wstring className;
    bool borderless = false;
    bool noRedirectionBitmap = false;
};

class DesktopWindow;

class WindowList : public aw::ModuleWithFactory<WindowList> {
public:
    ~WindowList() override;
    bool Add(std::unique_ptr<DesktopWindow> window, const WindowOptions& options);
    void Run();
    bool Update();
    bool UpdateWindow(DesktopWindow& window);
    void RequestStop();
    aw::gfx::RenderSystem& Renderer() const { return renderer; }

private:
    friend class aw::ModuleWithFactory<WindowList>;
    WindowList();

    std::vector<std::unique_ptr<DesktopWindow>> windows;
    DesktopWindow* current = nullptr;
    std::atomic<bool> stop{false};
    aw::gfx::RenderSystem& renderer;
};

void RunDesktopMessageLoop(aw::ModuleSystem& modules);
void RequestDesktopStop();

class DesktopWindow {
public:
    explicit DesktopWindow(WindowList& owner);
    virtual ~DesktopWindow();
    DesktopWindow(const DesktopWindow&) = delete;
    DesktopWindow& operator=(const DesktopWindow&) = delete;

    virtual bool Create(const WindowOptions& options);
    virtual LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam);
    virtual bool Update();

    BOOL Show();
    HWND NativeHandle() const { return hwnd; }

protected:
    WindowList& owner;
    WindowOptions options;
    HWND hwnd = nullptr;

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);

    bool closing = false;
};

class D3D9WindowDevice : public aw::ModuleWithFactory<D3D9WindowDevice> {
public:
    ~D3D9WindowDevice() override;
    D3D9WindowDevice() = default;
    D3D9WindowDevice(const D3D9WindowDevice&) = delete;
    D3D9WindowDevice& operator=(const D3D9WindowDevice&) = delete;

    HRESULT Create(HWND hwnd);
    HRESULT BeginFrame();
    HRESULT Present();
    HRESULT Reset();

    IDirect3DDevice9Ex* Device() const { return device; }
private:
    IDirect3D9Ex* d3d = nullptr;
    IDirect3DDevice9Ex* device = nullptr;

public:
    D3DPRESENT_PARAMETERS parameters{};
};

class RenderWindow : public DesktopWindow {
public:
    // The caller supplies the same UI DPI object through a direct reference.
    RenderWindow(WindowList& owner, aw::gfx::RenderSystem& renderer,
                 D3D9WindowDevice& graphics, aw::ui::Dpi& dpi);
    ~RenderWindow() override;

    bool Create(const WindowOptions& options) override;
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;
    bool Update() override;

private:
    aw::gfx::RenderSystem& renderer;
    aw::Mutex renderMutex;
    unsigned frameCount = 0;
    D3D9WindowDevice& graphics;
    aw::ui::Dpi& dpi;
};

struct DesktopWindowSetup {
    RenderWindow* window = nullptr;
    aw::gfx::ResourceRef<aw::gfx::Texture> icon;
};

DesktopWindowSetup OpenDesktopWindow(WindowList& windows, aw::ui::Dpi& dpi, aw::hk::Win32Input& input,
                                     std::wstring title, std::wstring className);

} // namespace devldr
