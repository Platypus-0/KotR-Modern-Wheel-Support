#include "core/Settings.h"
#include "debug/DebugPanel.h"
#include "input/ControlsSettings.h"
#include "io/FfbSettings.h"
#include "io/MozaLed.h"
#include "platform/ForceFeedback.h"
#include "third_party/imgui/imgui.h"

#include <algorithm>
#include <cstdio>

void DrawWheelSection() {
    ImGui::TextDisabled("Force feedback и педали; действуют сразу и сохраняются в config.");
    float gain = gFfbSettings.gain;
    if (ImGui::SliderFloat("Уровень отдачи (FFB)", &gain, 0.0f, 2.0f, "%.2f")) {
        gFfbSettings.gain = gain;
        platform::FfbSetGlobalGain(gain);
        SaveSettings();
    }
    float gamma = gControlsSettings.pedalGamma;
    if (ImGui::SliderFloat("Чувствительность педалей", &gamma, 0.3f, 3.0f, "%.2f")) {
        gControlsSettings.pedalGamma = gamma;
        SaveSettings();
    }
    ImGui::TextDisabled("gamma > 1 - мягче начало нажатия, < 1 - резче");
    float wheelDeg = gControlsSettings.wheelVisualDegrees;
    ImGui::SetNextItemWidth(120.0f);
    ImGui::InputFloat("Угол руля в кабине, град", &wheelDeg, 0.0f, 0.0f, "%.0f");
    if (ImGui::IsItemDeactivatedAfterEdit()) {
        gControlsSettings.wheelVisualDegrees = std::clamp(wheelDeg, 180.0f, 1440.0f);
        SaveSettings();
    }
    ImGui::SameLine();
    ImGui::TextDisabled("пресеты:");
    const float presets[] = {360.0f, 540.0f, 820.0f, 900.0f, 1080.0f, 1440.0f};
    for (float p : presets) {
        ImGui::SameLine();
        char label[16];
        std::snprintf(label, sizeof(label), "%.0f", p);
        if (ImGui::Button(label)) {
            gControlsSettings.wheelVisualDegrees = p;
            SaveSettings();
        }
    }
    ImGui::TextDisabled("Полный поворот визуального руля; под угол физического руля");
    ImGui::Separator();
    bool led = gControlsSettings.ledTacho;
    if (ImGui::Checkbox("LED-тахометр на руле", &led)) {
        gControlsSettings.ledTacho = led;
        if (led) {
            mozaled::Init();
        } else {
            mozaled::Shutdown();
        }
        SaveSettings();
    }
    ImGui::TextDisabled("Шкала оборотов на светодиодах. Работает на Moza R3/R5 (legacy-протокол);");
    ImGui::TextDisabled("нужно закрыть Pit House (держит serial-порт). Другие рули не поддерживаются.");
}
