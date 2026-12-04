#pragma once

namespace aw::csgo::sdk {
class PanoramaHudElement;
extern void* deathNoticeHud;
extern PanoramaHudElement* (__thiscall *findDeathNoticeElement)(void*, const char*);
PanoramaHudElement* FindHudElement(const char* name);
extern void (__thiscall *clearDeathNotices)(void*);
void ForceFullUpdate();
}
