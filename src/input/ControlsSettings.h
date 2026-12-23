#pragma once
#include "core/config/Section.h"

#include <SDL3/SDL_platform.h>

#if defined(__ANDROID__) || defined(SDL_PLATFORM_IOS)
inline constexpr bool kDefaultTouchControls = true;
#else
inline constexpr bool kDefaultTouchControls = false;
#endif

// Экранное управление: группа controls файла config/settings.json
struct ControlsSettings : config::Section<ControlsSettings, config::Scope::User> {
    // Руль - касанием экрана или наклоном устройства (акселерометр)
    enum class Steer : uint8 {
        Touch,
        Tilt,
    };

    static constexpr const char* kSteerNames[] = {"touch", "tilt"};

    CONFIG_FIELD(bool, touch, kDefaultTouchControls, {.label = "Сенсорное управление"})
    CONFIG_FIELD(Steer, steer, Steer::Touch, {.label = "Руль", .tooltip = "touch - касанием экрана, tilt - наклоном устройства; без датчика - касанием", .names = kSteerNames})
    // Второе устройство (КПП отдельным USB), опрашивается параллельно с рулём.
    // Выбор по USB VID/PID - привязки не теряются при переподключении в другой порт
    CONFIG_FIELD(int32, secondaryVendor, 0, {.min = 0, .max = 65535, .label = "Второе устройство: VID", .tooltip = "USB VID второго устройства (КПП); 0 - не выбрано"})
    CONFIG_FIELD(int32, secondaryProduct, 0, {.min = 0, .max = 65535, .label = "Второе устройство: PID", .tooltip = "USB PID второго устройства (КПП); 0 - не выбрано"})
    // H-образная КПП: передачи включаются напрямую кнопками шифтера, отпущенная
    // ручка - нейтраль. Работает на механической КПП (autgb=off)
    CONFIG_FIELD(bool, hPattern, false, {.label = "H-образная КПП", .tooltip = "Прямое включение передач кнопками шифтера; нейтраль при отпущенной ручке. Нужна механическая КПП"})
    // Сцепление: код оси педали (300 + 4*слот + вариант), -1 - не назначена.
    // requireClutch: передача не включается без выжима; без привязанной оси или
    // при выключенном требовании - авто-сцепление
    CONFIG_FIELD(int32, clutchAxis, -1, {.min = -1, .max = 400, .label = "Ось сцепления", .tooltip = "Код оси педали сцепления; -1 - не назначена"})
    CONFIG_FIELD(bool, requireClutch, false, {.label = "Требовать выжим сцепления", .tooltip = "Передача включается только при выжатой педали; без педали - авто-сцепление"})
};

extern ControlsSettings& gControlsSettings;
