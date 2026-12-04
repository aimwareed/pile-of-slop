#include "variablemgr.hpp"
#include "console.hpp"
#include "objectmgr.hpp"
#include "../aw-core-x86/crc32.hpp"
#include "../aw-core-x86/diskfile.hpp"
#include "../aw-core-x86/simplerandom.hpp"
#include "../aw-core-x86/string.hpp"

namespace aw::ui {
VariableMgr::VariableMgr() {
    auto* system = GetModuleSystem();
    system->RegisterCallback(this, 0, CallbackFlags::Default, &VariableMgr::OnConfigSave);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &VariableMgr::OnConfigLoad);
    system->RegisterCallback(this, 0, CallbackFlags::Default, &VariableMgr::OnConfigReset);
    context = GetModuleMgr()->FindOrCreateModule<Context>();
}

std::string VariableMgr::Save(bool settings) {
    ConfigSave event;
    event.settings = settings;
    GetModuleSystem()->RunCallbacks(event);
    return event.data;
}
void VariableMgr::Reset() {
    ConfigReset event;
    GetModuleSystem()->RunCallbacks(event);
}
void VariableMgr::Load(std::string_view data, bool settings) {
    ConfigLoad event;
    event.data = data;
    event.settings = settings;
    GetModuleSystem()->RunCallbacks(event);
}

void VariableMgr::OnConfigSave(ConfigSave& event) {
    MutexLock guard(context->mutex);
    for (auto* object : context->objectMgr->ordered) {
        if (object->fullName.empty()) continue;
        if (!event.settings && (object->GetFlag(ObjectFlag::SkipConfig) || object->GetFlag(ObjectFlag::Restricted))) continue;
        event.data += object->SaveToCommand(false);
    }
}
void VariableMgr::OnConfigReset(ConfigReset&) {
    MutexLock guard(context->mutex);
    for (auto* object : context->objectMgr->ordered)
        if (!object->fullName.empty()) object->Reset();
}
void VariableMgr::OnConfigLoad(ConfigLoad& event) {
    MutexLock guard(context->mutex);
    auto text = event.data.substr(0, event.data.find('\0'));
    while (!text.empty()) {
        auto start = text.find_first_not_of(" \r\n");
        if (start == text.npos) break;
        text.remove_prefix(start);
        auto end = text.find('\n');
        auto line = text.substr(0, end);
        line = line.substr(0, line.find('\r'));
        auto space = line.find(' ');
        auto name = line.substr(0, space);
        auto args = space == line.npos ? std::string_view{} : line.substr(space);
        auto first = args.find_first_not_of(' ');
        args.remove_prefix(first == args.npos ? args.size() : first);
        if (auto* object = context->objectMgr->FindObject(name)) {
            if (event.settings) object->Load(args);
            else if (!object->GetFlag(ObjectFlag::SkipConfig)) object->LoadChecked(args);
        } else if (context->commands->FindCommand(name)) {
            if (auto* console = context->GetConsole()) {
                std::string command(name);
                command += ' ';
                command += args;
                console->ExecuteCommand(command.c_str(), 0);
            }
        }
        if (end == text.npos) break;
        text.remove_prefix(end + 1);
    }
}

void VariableMgr::CryptConfigData(unsigned char* data, unsigned int size, unsigned int key) {
    for (unsigned int i = 0; i < size; ++i)
        data[i] ^= static_cast<unsigned char>(i + (key >> (8 * (i & 3))));
}

std::string VariableMgr::ReadConfigData(std::string_view name) {
    auto file = DiskFile::Open(UTF8ToUTF16(name), DiskFile::OpenMode::Read);
    unsigned int key, crc;
    if (!file || !file.Read(&key, 4) || !file.Read(&crc, 4)) return {};
    const int size = file.Size() - 8;
    if (size <= 0) return {};
    std::string data(size, '\0');
    if (!file.Read(data.data(), size)) return {};
    CryptConfigData(reinterpret_cast<unsigned char*>(data.data()), size, key);
    auto end = data.find('\0');
    if (end == data.npos) return {};
    data.resize(end);
    return data;
}

void VariableMgr::WriteConfigData(std::string_view name, std::string_view data) {
    auto file = DiskFile::Open(UTF8ToUTF16(name), DiskFile::OpenMode::Write);
    if (!file) return;
    SimpleRandomBase32 random;
    unsigned int key = random.Rand32();
    auto crc = Crc32(data.data(), static_cast<unsigned int>(data.size()));
    std::string bytes(data);
    bytes.push_back('\0');
    CryptConfigData(reinterpret_cast<unsigned char*>(bytes.data()), static_cast<unsigned int>(bytes.size()), key);
    file.Write(&key, 4);
    file.Write(&crc, 4);
    file.Write(bytes.data(), static_cast<int>(bytes.size()));
    SimpleRandomBase32 paddingRandom;
    std::vector<unsigned char> padding(100 + paddingRandom.Rand15() % 1000);
    for (auto& byte : padding) byte = static_cast<unsigned char>(paddingRandom.Rand15());
    file.Write(padding.data(), static_cast<int>(padding.size()));
}
void VariableMgr::LoadConfig(std::string_view name) {
    const auto data = ReadConfigData(name);
    if (data.empty()) return;
    currentConfig = name;
    Load(data, false);
}
void VariableMgr::ResetConfig(std::string_view name) {
    WriteConfigData(name, " ");
    Reset();
    currentConfig = name;
}
void VariableMgr::SaveConfig(std::string_view name) {
    WriteConfigData(name, Save(false));
    currentConfig = name;
}
} // namespace aw::ui
