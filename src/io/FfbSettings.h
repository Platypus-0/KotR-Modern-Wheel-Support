#pragma once
#include "core/config/Section.h"

// Force feedback руля: файл config/dev/ffb.json
struct FfbSettings : config::Section<FfbSettings> {
    CONFIG_FIELD(float, gain, 1.0f, {.min = 0.0, .max = 2.0, .label = "Уровень отдачи", .tooltip = "Общий множитель силы всех эффектов FFB", .format = "%.2f"})
    CONFIG_FIELD(float, steerDamping, 1.0f, {.min = 0.0, .max = 10.0, .label = "Демпфирование руля", .tooltip = "Сопротивление повороту руля пропорционально скорости поворота руля водителем; 0 - выключено", .format = "%.2f"})
    CONFIG_FIELD(float, driftSmoothing, 0.15f, {.min = 0.0, .max = 0.5, .label = "Сглаживание увода, с", .tooltip = "Постоянная времени фильтра силы увода; гасит одиночные кадры-выбросы подвески", .format = "%.2f"})
    CONFIG_FIELD(float, overtravelDeadband, 0.15f, {.min = 0.0, .max = 1.0, .label = "Порог перепробега подвески", .tooltip = "Меньшая дрожь подвески в силу увода не проходит; реальный пробой подвески проходит", .format = "%.2f"})
    CONFIG_FIELD(bool, roadFeel, true, {.label = "Дорожные эффекты FFB", .tooltip = "Увод руля, вибрация бездорожья и повреждение рулевого; выключить для диагностики источника вибрации"})
};

inline FfbSettings gFfbSettings;
