#pragma once
#include "../aw-gfx-x86/color.hpp"
#include "../csgo-sdk-x86/materialsystem.hpp"

namespace aw::csgo::mod {
class ChamsMaterial {
public:
    virtual ~ChamsMaterial();
    virtual bool Init(const char* script, const char* shader);
    virtual void SetIgnoreZ(bool ignore);
    virtual void SetColor(float r, float g, float b, float a);
    void SetColor(gfx::Color color);
    sdk::Material* material = nullptr;
private:
    sdk::MaterialVar* envmapTint = nullptr;
};
}
