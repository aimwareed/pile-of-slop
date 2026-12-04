#pragma once
#include "listbox.hpp"

namespace aw::ui {
struct FileBrowserFolder {
    std::string path;
    bool expanded;
};

class FileBrowser : public Listbox {
public:
    explicit FileBrowser(ObjectBase* parent);
    ~FileBrowser() override;
    void Refresh();
    bool (*marked)(FileBrowser*, unsigned int) = nullptr;
protected:
    static void FormatCallback(FileBrowser* browser, unsigned int index, std::string& label);
    static bool SelectCallback(FileBrowser* browser, unsigned int index);
    static bool ShowEntryCallback(FileBrowser* browser, unsigned int index);
private:
    std::vector<FileBrowserFolder> folders;
};
} // namespace aw::ui
