#pragma once
#include "core/IntTypes.h"

// Коды ввода: индекс в gKeyEntries для клавиш и кнопок, 300 + 4 * слот + вариант
// для осей. Коды пишутся в профиль водителя ($dev_NNN) как есть.
//   0..255   - виртуальные коды клавиш
//   256, 258 - левая и правая кнопки мыши
//   259..290 - кнопки джойстика, 291..294 - направления POV
//   300..331 - оси джойстика (слоты 0..7), 332..355 - оси геймпада (слоты 8..13)
//   400..435 - кнопки геймпада, затем курки и направления стиков как кнопки
namespace input {

constexpr int32 kCodeUnbound = -1;

constexpr int32 kCodeMouseLeft  = 256;
constexpr int32 kCodeMouseRight = 258;

constexpr int32 kCodeJoyButtonFirst = 259;
constexpr int32 kJoyButtonCount     = 32;
constexpr int32 kCodeJoyPovFirst    = kCodeJoyButtonFirst + kJoyButtonCount;
constexpr int32 kJoyPovDirCount     = 4; // вверх, влево, вниз, вправо
constexpr int32 kCodeJoyEnd         = kCodeJoyPovFirst + kJoyPovDirCount;

// Второе устройство (например, КПП отдельным USB): свой диапазон кодов кнопок и
// POV, опрашивается параллельно с основным
constexpr int32 kCodeJoy2ButtonFirst = 500;
constexpr int32 kJoy2ButtonCount     = 32;
constexpr int32 kCodeJoy2PovFirst    = kCodeJoy2ButtonFirst + kJoy2ButtonCount;
constexpr int32 kJoy2PovDirCount     = 4;
constexpr int32 kCodeJoy2End         = kCodeJoy2PovFirst + kJoy2PovDirCount;

// Варианты кода оси: половина хода от центра или полный ход от края
enum AxisVariant : int32 {
    kAxisPlus         = 0,
    kAxisMinus        = 1,
    kAxisPlusFull     = 2,
    kAxisMinusFull    = 3,
    kAxisVariantCount = 4,
};

// Слоты осей - индексы gAxisEntries
constexpr int32 kJoyAxisSlotCount = 8;
enum PadAxisSlot : int32 {
    kSlotPadLeftX = kJoyAxisSlotCount,
    kSlotPadLeftY,
    kSlotPadRightX,
    kSlotPadRightY,
    kSlotPadLeftTrigger,
    kSlotPadRightTrigger,
    kAxisSlotCount,
};
constexpr int32 kPadAxisSlotCount = kAxisSlotCount - kJoyAxisSlotCount;

constexpr int32 kCodeAxisFirst = 300;
constexpr int32 kCodeAxisEnd   = kCodeAxisFirst + static_cast<int32>(kAxisVariantCount) * static_cast<int32>(kAxisSlotCount);

// Кнопки геймпада: именованные в порядке platform::GamepadButton, затем курки
// и стики как кнопки (срабатывают за половиной хода)
constexpr int32 kCodePadFirst        = 400;
constexpr int32 kPadNamedButtonCount = 26;
constexpr int32 kCodePadTriggerFirst = kCodePadFirst + kPadNamedButtonCount;
constexpr int32 kPadTriggerCount     = 2; // левый, правый
constexpr int32 kCodePadStickFirst   = kCodePadTriggerFirst + kPadTriggerCount;
constexpr int32 kPadStickDirCount    = 8; // левый стик вверх, вниз, влево, вправо, затем правый
constexpr int32 kCodePadEnd          = kCodePadStickFirst + kPadStickDirCount;

enum PadStickDir : int32 {
    kStickUp    = 0,
    kStickDown  = 1,
    kStickLeft  = 2,
    kStickRight = 3,
};

// Размер gKeyEntries и таблицы имён: наибольший код + 1 (второе устройство)
constexpr int32 kKeyEntryCount = kCodeJoy2End;

// Кнопки устройства с таймером отпускания: кнопки и POV джойстика, затем все
// кнопки геймпада, затем кнопки и POV второго устройства
constexpr int32 kJoyDeviceKeyCount  = kCodeJoyEnd - kCodeJoyButtonFirst;
constexpr int32 kPadDeviceKeyCount  = kCodePadEnd - kCodePadFirst;
constexpr int32 kJoy2DeviceKeyCount = kCodeJoy2End - kCodeJoy2ButtonFirst;
constexpr int32 kDeviceKeyCount     = kJoyDeviceKeyCount + kPadDeviceKeyCount + kJoy2DeviceKeyCount;
// Индекс первого кода второго устройства в общем ряду DeviceKeyCode
constexpr int32 kJoy2DeviceKeyBase = kJoyDeviceKeyCount + kPadDeviceKeyCount;

constexpr int32 AxisCode(int32 slot, int32 variant) {
    return kCodeAxisFirst + kAxisVariantCount * slot + variant;
}

constexpr bool IsAxisCode(int32 code) {
    return code >= kCodeAxisFirst && code < kCodeAxisEnd;
}

constexpr int32 AxisSlotOfCode(int32 code) {
    return (code - kCodeAxisFirst) / kAxisVariantCount;
}

constexpr int32 AxisVariantOfCode(int32 code) {
    return (code - kCodeAxisFirst) % kAxisVariantCount;
}

// Код, у которого есть запись gKeyEntries; kCodeUnbound указывает на нулевую
// запись перед таблицей
constexpr bool IsKeyCode(int32 code) {
    return (code >= kCodeUnbound && code < kCodeJoyEnd) || (code >= kCodePadFirst && code < kCodePadEnd) || (code >= kCodeJoy2ButtonFirst && code < kCodeJoy2End);
}

// Код кнопки/POV второго устройства
constexpr bool IsJoy2Code(int32 code) {
    return code >= kCodeJoy2ButtonFirst && code < kCodeJoy2End;
}

constexpr bool IsPadCode(int32 code) {
    return (code >= kCodePadFirst && code < kCodePadEnd) || (IsAxisCode(code) && AxisSlotOfCode(code) >= kJoyAxisSlotCount);
}

constexpr int32 DeviceKeyCode(int32 index) {
    if (index < kJoyDeviceKeyCount) {
        return kCodeJoyButtonFirst + index;
    }
    if (index < kJoy2DeviceKeyBase) {
        return kCodePadFirst + (index - kJoyDeviceKeyCount);
    }
    return kCodeJoy2ButtonFirst + (index - kJoy2DeviceKeyBase);
}

constexpr int32 PadButtonCode(int32 button) {
    return kCodePadFirst + button;
}

constexpr int32 PadTriggerCode(int32 trigger) {
    return kCodePadTriggerFirst + trigger;
}

constexpr int32 PadStickCode(int32 stick, PadStickDir dir) {
    return kCodePadStickFirst + 4 * stick + dir;
}

} // namespace input
