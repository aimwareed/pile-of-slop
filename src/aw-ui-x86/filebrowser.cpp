#include "filebrowser.hpp"
#include "context.hpp"
#include "resources.hpp"
#include "../aw-core-x86/string.hpp"
#include <algorithm>

namespace aw::ui {
FileBrowser::FileBrowser(ObjectBase* parent) : Listbox(parent) {
    format = [](Listbox* list, unsigned i, std::string& label) { FormatCallback(static_cast<FileBrowser*>(list), i, label); };
    onSelect = [](Listbox* list, unsigned i) { return SelectCallback(static_cast<FileBrowser*>(list), i); };
    filter = [](Listbox* list, unsigned i) { return ShowEntryCallback(static_cast<FileBrowser*>(list), i); };
}
FileBrowser::~FileBrowser() = default;

void FileBrowser::Refresh() {
    folders.clear();
    for (std::size_t i = 0; i < entries.size(); ++i) {
        const auto slash = entries[i].name.rfind('/');
        if (slash == std::string::npos) continue;
        auto path = entries[i].name.substr(0, slash + 1);
        auto folder = folders.begin();
        while (folder != folders.end() && !AnsiLowerCompare(folder->path, path)) ++folder;
        if (folder != folders.end()) continue;
        entries.insert(entries.begin() + i, ListboxEntry{path, context->resources->folderIcon});
        folders.push_back({std::move(path), false});
        ++i;
    }
    std::sort(entries.begin(), entries.end(), [](const ListboxEntry& a, const ListboxEntry& b) {
        return a.name < b.name;
    });
}

bool FileBrowser::SelectCallback(FileBrowser* browser, unsigned int index) {
    auto path = browser->GetEntry(index);
    for (auto& folder : browser->folders) {
        if (AnsiLowerCompare(folder.path, path)) {
            folder.expanded = !folder.expanded;
            return false;
        }
    }
    return true;
}

bool FileBrowser::ShowEntryCallback(FileBrowser* browser, unsigned int index) {
    auto path = browser->GetEntry(index);
    for (auto& folder : browser->folders)
        if (!folder.expanded && path.starts_with(folder.path) && path != folder.path) return false;
    return true;
}

void FileBrowser::FormatCallback(FileBrowser* browser, unsigned int index, std::string& label) {
    const FileBrowserFolder* closest = nullptr;
    unsigned depth = 0;
    for (auto& folder : browser->folders) {
        if (!label.starts_with(folder.path)) continue;
        ++depth;
        if (!closest || closest->path.size() <= folder.path.size()) closest = &folder;
    }
    const bool isFolder = closest && label == closest->path;
    if (isFolder) --depth;
    if (label.size() >= 2) {
        const auto slash = label.rfind('/', label.size() - 2);
        if (slash != std::string::npos) label.erase(0, slash + 1);
    }
    const unsigned indent = 4 * depth;
    label.insert(0, indent, ' ');
    if (isFolder) {
        if (!closest->expanded) label.insert(indent, "\xff\x02\x7f\x7f\x7f\xff");
    } else if (!closest || closest->expanded) {
        if (browser->marked && browser->marked(browser, index)) label.insert(indent, "\xff\x02\x22\xb1\x4c\xff\xff\x01\x02");
        else if (index == browser->selected) label.insert(indent, "\xff\xff\xff\xff\xff\xff\xff\x01\x02");
    }
}
} // namespace aw::ui
