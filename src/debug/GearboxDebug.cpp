#include "core/Settings.h"
#include "debug/DebugPanel.h"
#include "input/ControlsSettings.h"
#include "input/InputCodes.h"
#include "input/InputManager.h"
#include "input/InputPoll.h"
#include "io/Joystick.h"
#include "platform/Joystick.h"
#include "third_party/imgui/imgui.h"
#include "ui/menu/MenuControls.h"

#include <cmath>
#include <cstdio>

namespace {

struct GearRow {
    const char* mLabel;
    int32 mAction;
};

const GearRow kGears[] = {
    {"Передача 1", kActionGear1},
    {"Передача 2", kActionGear2},
    {"Передача 3", kActionGear3},
    {"Передача 4", kActionGear4},
    {"Передача 5", kActionGear5},
    {"Передача 6", kActionGear6},
    {"Передача 7", kActionGear7},
    {"Задний ход", kActionGearReverse},
    {"Нейтраль", kActionGearNeutral},
};

// Калибровка: индекс строки kGears, для которой ждём нажатия кнопки шифтера (-1 - нет)
int32 sWaiting = -1;
bool sPrevPressed[input::kJoy2DeviceKeyCount] {};
// Калибровка оси сцепления: ждём нажатия педали и опорные значения осей
bool sWaitingClutch = false;
float sClutchBase[input::kJoyAxisSlotCount] {};

int32 BindingCode(int32 action) {
    const KeyEntry* entry = gKeyBindAltPtrs[action];
    return entry ? static_cast<int32>(entry - gKeyEntries) : -1;
}

void DrawDeviceSelector() {
    const int32 secondary = platform::JoystickSecondaryIndex();
    char preview[300];
    if (secondary >= 0) {
        std::snprintf(preview, sizeof(preview), "%s", gJoyDeviceTable[secondary].mInstanceName);
    } else {
        std::snprintf(preview, sizeof(preview), "нет");
    }
    if (ImGui::BeginCombo("Второе устройство (КПП)", preview)) {
        if (ImGui::Selectable("нет", secondary < 0)) {
            gControlsSettings.secondaryVendor  = 0;
            gControlsSettings.secondaryProduct = 0;
            ApplySecondaryDevice();
            SaveSettings();
        }
        for (int32 i = 0; i < gJoyDeviceCount; ++i) {
            char label[340];
            std::snprintf(label, sizeof(label), "%s  [%04X:%04X]", gJoyDeviceTable[i].mInstanceName, gJoyDeviceTable[i].mVendor, gJoyDeviceTable[i].mProduct);
            if (ImGui::Selectable(label, secondary == i)) {
                gControlsSettings.secondaryVendor  = gJoyDeviceTable[i].mVendor;
                gControlsSettings.secondaryProduct = gJoyDeviceTable[i].mProduct;
                ApplySecondaryDevice();
                SaveSettings();
            }
        }
        ImGui::EndCombo();
    }
}

void DrawCalibration() {
    if (!gMenuControls) {
        return;
    }
    if (!platform::JoystickSecondarySelected()) {
        ImGui::TextColored(ImVec4(1.0f, 0.6f, 0.2f, 1.0f), "Второе устройство не выбрано - выберите его выше");
        return;
    }
    if (sWaiting >= 0) {
        ImGui::Text("Переведите шифтер в положение для: %s", kGears[sWaiting].mLabel);
        for (int32 i = 0; i < input::kJoy2DeviceKeyCount; ++i) {
            const bool pressed = gKeyEntries[input::kCodeJoy2ButtonFirst + i].pressed != 0;
            if (pressed && !sPrevPressed[i]) {
                gMenuControls->AssignBindingAlt(kGears[sWaiting].mAction, input::kCodeJoy2ButtonFirst + i);
                sWaiting = -1;
                break;
            }
            sPrevPressed[i] = pressed;
        }
        if (sWaiting >= 0 && ImGui::Button("Отмена")) {
            sWaiting = -1;
        }
        return;
    }
    for (int32 i = 0; i < static_cast<int32>(ARRAY_SIZE(kGears)); ++i) {
        const int32 code    = BindingCode(kGears[i].mAction);
        const char* keyName = code >= 0 ? GetKeyName(code) : nullptr;
        ImGui::Text("%-12s %s", kGears[i].mLabel, keyName ? keyName : "-");
        ImGui::SameLine();
        char btnId[32];
        std::snprintf(btnId, sizeof(btnId), "Назначить##gear%d", i);
        if (ImGui::Button(btnId)) {
            sWaiting = i;
            for (int32 k = 0; k < input::kJoy2DeviceKeyCount; ++k) {
                sPrevPressed[k] = gKeyEntries[input::kCodeJoy2ButtonFirst + k].pressed != 0;
            }
        }
        ImGui::SameLine();
        char clrId[32];
        std::snprintf(clrId, sizeof(clrId), "Сброс##gear%d", i);
        if (ImGui::Button(clrId)) {
            gMenuControls->AssignBindingAlt(kGears[i].mAction, input::kCodeUnbound);
        }
    }
}

void DrawClutchCalibration() {
    const int32 code    = gControlsSettings.clutchAxis;
    const char* keyName = input::IsAxisCode(code) ? GetKeyName(code) : nullptr;
    ImGui::Text("Сцепление    %s", keyName ? keyName : "-");
    ImGui::SameLine();
    if (ImGui::Button("Назначить##clutch")) {
        sWaitingClutch = true;
        for (int32 i = 0; i < input::kJoyAxisSlotCount; ++i) {
            sClutchBase[i] = gAxisEntries[i].value;
        }
    }
    ImGui::SameLine();
    if (ImGui::Button("Сброс##clutch")) {
        gControlsSettings.clutchAxis = -1;
        SaveSettings();
    }
    if (!sWaitingClutch) {
        return;
    }
    ImGui::Text("Нажмите педаль сцепления до упора");
    double delta = 0.0;
    int32 axis   = -1;
    for (int32 i = 0; i < input::kJoyAxisSlotCount; ++i) {
        const double d = gAxisEntries[i].value - sClutchBase[i];
        if (axis < 0 || std::fabs(d) > std::fabs(delta)) {
            delta = d;
            axis  = i;
        }
    }
    if (axis >= 0) {
        const double base = std::fabs(sClutchBase[axis]);
        int32 variant     = -1;
        if (base < 0.7 && std::fabs(delta) > 0.55) {
            variant = delta > 0.0 ? input::kAxisPlus : input::kAxisMinus;
        } else if (base > 0.7 && std::fabs(delta) > 1.4) {
            variant = delta > 0.0 ? input::kAxisPlusFull : input::kAxisMinusFull;
        }
        if (variant >= 0) {
            gControlsSettings.clutchAxis = input::AxisCode(axis, variant);
            SaveSettings();
            sWaitingClutch = false;
        }
    }
    if (ImGui::Button("Отмена##clutch")) {
        sWaitingClutch = false;
    }
}

} // namespace

void DrawGearboxSection() {
    ImGui::TextDisabled("H-образная КПП и второе устройство (КПП отдельным USB). Привязки сохраняются в профиль водителя.");
    bool hPattern = gControlsSettings.hPattern;
    if (ImGui::Checkbox("H-образная КПП (работает на механической КПП)", &hPattern)) {
        gControlsSettings.hPattern = hPattern;
        SaveSettings();
    }
    DrawDeviceSelector();
    ImGui::Separator();
    DrawCalibration();
    ImGui::Separator();
    bool requireClutch = gControlsSettings.requireClutch;
    if (ImGui::Checkbox("Требовать выжим сцепления для переключения", &requireClutch)) {
        gControlsSettings.requireClutch = requireClutch;
        SaveSettings();
    }
    DrawClutchCalibration();
}
