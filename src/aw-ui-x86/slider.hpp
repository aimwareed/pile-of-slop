#pragma once
#include "object.hpp"

namespace aw::ui {
class Slider;
void SliderFormatDefault(Slider* slider, char* buffer);
void SliderFormatDegrees(Slider* slider, char* buffer);
void SliderFormatMilliseconds(Slider* slider, char* buffer);
void SliderFormatPercent(Slider* slider, char* buffer);
void SliderFormatRPM(Slider* slider, char* buffer);

class SliderUpdate {
public:
    ObjectUpdate& update;
    Rect bounds, bar, track, add, subtract;
};

class Slider : public Object<Slider> {
public:
    static constexpr unsigned int typeId = 1479726775;
    explicit Slider(ObjectBase* parent);
    float GetValue();
    float GetMin() const { return minimum; }
    float GetMax() const { return maximum; }
    void SetRange(float low, float high, float increment);
    void SetMin(float low) { minimum = low; }
    void SetMax(float high) { maximum = high; }
    void SetStep(float increment) { step = increment; }
    void SetValue(float number);
    void SetDefaultValue(float number) { defaultValue = number; SetValue(number); }
    void SetFormat(void (*formatter)(Slider*, char*)) { format = formatter; }
    void Update(ObjectUpdate& update) override;
    std::string Save() override;
    void Load(std::string_view text) override;
    void SetDefault() override;
    void Reset() override;
    void DrawSliderBar(SliderUpdate& frame);
    void DrawSliderButton(SliderUpdate& frame);
    void UpdateSliderButton(SliderUpdate& frame);
private:
    float Bounded(float number) const;
    float Snapped(float number) const;
    float value = 0, defaultValue = 0;
    float minimum = 0, maximum = 0, step = 1;
    bool dragging = false;
    float hover = 0, subtractHover = 0, addHover = 0;
    float displayValue = 0;
    void (*format)(Slider*, char*) = SliderFormatDefault;
};
} // namespace aw::ui
