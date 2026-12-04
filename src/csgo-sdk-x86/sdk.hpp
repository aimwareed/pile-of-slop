#pragma once
#include "../aw-core-x86/modulesystem.hpp"
#include "../aw-core-x86/processmodule.hpp"

namespace aw::csgo::sdk {
extern ProcessModuleInfo clientdll, serverdll, enginedll;
extern int* g_smokeGrenades;
extern bool* g_bPreventRent;
extern double (__cdecl *Plat_FloatTime)();
extern unsigned int (__fastcall *MD5_PseudoRandom)(unsigned int);
extern bool (__cdecl *RevealCompetitiveRanks)(void*);
extern void (__fastcall *SendClanTag)(const char*, const char*);
extern double* host_remainder;

class SDKInitializer : public Module<SDKInitializer> {
public:
    SDKInitializer();
    void OnInit(CommonInit&);
protected:
    void InitModules();
    void InitInterfaces();
    void InitPointers();
    void InitConVars();
};
}
