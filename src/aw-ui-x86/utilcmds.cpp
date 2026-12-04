#include "utilcmds.hpp"
#include "concommand.hpp"
#include "objectmgr.hpp"
#include <cmath>
#include <cstdlib>
#include <fmt/format.h>

namespace aw::ui {
void ConCommand::SetDescription(std::string_view text) { description = text; }

UtilCommands::UtilCommands() {
    GetModuleSystem()->RegisterCallback(this, 0, CallbackFlags::Default, &UtilCommands::OnRegisterCmds);
}

void UtilCommands::OnRegisterCmds(RegisterCommands& event) {
    commands = event.commands;
    objects = commands->context->objectMgr;
    commands->RegisterCommand("loopvar", CommandThunk<UtilCommands, &UtilCommands::LoopVar>, this)->SetDescription("Loop integer in given range and step (loopvar name min max step)");
    commands->RegisterCommand("loopvarf", CommandThunk<UtilCommands, &UtilCommands::LoopVarF>, this)->SetDescription("Loop float in given range and step (loopvar name min max step)");
}

void UtilCommands::LoopVar(CommandContext::Arguments& args) {
    if (args.size() < 4) return;
    auto* object = objects->FindObject(args[1]);
    if (!object) return;
    const int current = std::atoi(object->Save().c_str());
    const int minimum = std::atoi(args[2].c_str());
    const int range = detail::subtractPixels(std::atoi(args[3].c_str()), minimum);
    const int step = args.size() > 4 ? std::atoi(args[4].c_str()) : 1;
    if (range == 0) return;
    int offset = detail::subtractPixels(detail::addPixels(current, step), minimum);
    int remainder = static_cast<int>(static_cast<long long>(offset) % range);
    object->LoadChecked(fmt::to_string(detail::addPixels(minimum, remainder)));
}
void UtilCommands::LoopVarF(CommandContext::Arguments& args) {
    if (args.size() < 4) return;
    auto* object = objects->FindObject(args[1]);
    if (!object) return;
    if (object->GetFlag(ObjectFlag::Restricted)) {
        commands->Printf("{} is restricted.\n", object->fullName);
        return;
    }
    const float current = static_cast<float>(std::atof(object->Save().c_str()));
    const float minimum = static_cast<float>(std::atof(args[2].c_str()));
    const float range = static_cast<float>(std::atof(args[3].c_str()) - minimum);
    const float step = args.size() > 4 ? static_cast<float>(std::atof(args[4].c_str())) : 1.0f;
    object->LoadChecked(fmt::to_string(minimum + std::fmod(current - minimum + step, range)));
}
} // namespace aw::ui
