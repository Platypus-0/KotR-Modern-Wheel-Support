// clang-format off
#if defined(_WIN32)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <setupapi.h>
#endif
// clang-format on

#include "io/MozaLed.h"

#include "core/Log.h"

#if defined(_WIN32)

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace mozaled {
namespace {

// GUID_DEVINTERFACE_COMPORT
const GUID kComPortGuid = {0x86E0D1E0, 0x8089, 0x11D0, {0x9C, 0xE4, 0x08, 0x00, 0x3E, 0x30, 0x1F, 0x73}};

// База Moza - USB VID Gudsen; serial-порт CDC-ACM базы
constexpr uint16 kMozaVid = 0x346E;
// R3/R5 - legacy-профиль: полосу проксирует база (dev_id 19)
constexpr uint8 kDevBase = 19;
constexpr int kLedCount  = 10;

HANDLE sPort    = INVALID_HANDLE_VALUE;
DWORD sLastSend = 0;
bool sTried     = false;

void Log(const char* text) {
    WriteLogLine(text);
}

// Кадр протокола: 7E | len | group | dev | cmd... | payload... | checksum
void SendFrame(uint8_t group, uint8_t dev, const uint8_t* cmd, int cmdLen, const uint8_t* payload, int payloadLen) {
    if (sPort == INVALID_HANDLE_VALUE) {
        return;
    }
    uint8_t buf[64];
    int n    = 0;
    buf[n++] = 0x7E;
    buf[n++] = static_cast<uint8_t>(cmdLen + payloadLen);
    buf[n++] = group;
    buf[n++] = dev;
    std::memcpy(buf + n, cmd, cmdLen);
    n += cmdLen;
    if (payloadLen > 0) {
        std::memcpy(buf + n, payload, payloadLen);
        n += payloadLen;
    }
    uint8_t chk = 13;
    for (int i = 0; i < n; ++i) {
        chk = static_cast<uint8_t>(chk + buf[i]);
    }
    buf[n++]      = chk;
    DWORD written = 0;
    WriteFile(sPort, buf, n, &written, nullptr);
}

void SendValue(uint8_t group, uint8_t dev, const uint8_t* cmd, int cmdLen, uint32_t value, int nbytes, bool littleEndian) {
    uint8_t payload[4];
    for (int i = 0; i < nbytes; ++i) {
        payload[i] = static_cast<uint8_t>(value >> (8 * (littleEndian ? i : nbytes - 1 - i)));
    }
    SendFrame(group, dev, cmd, cmdLen, payload, nbytes);
}

// Поиск serial-порта базы Moza по VID Gudsen (имя порта может быть generic);
// предпочтение интерфейсу MI_00 (CDC-ACM базы) или имени с "Base"
bool FindBasePort(char* path, DWORD pathSize) {
    HDEVINFO devs = SetupDiGetClassDevsA(&kComPortGuid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (devs == INVALID_HANDLE_VALUE) {
        return false;
    }
    bool found         = false;
    char fallback[512] = {};
    SP_DEVICE_INTERFACE_DATA ifData {};
    ifData.cbSize = sizeof(ifData);
    for (DWORD i = 0; SetupDiEnumDeviceInterfaces(devs, nullptr, &kComPortGuid, i, &ifData); ++i) {
        DWORD req = 0;
        SetupDiGetDeviceInterfaceDetailA(devs, &ifData, nullptr, 0, &req, nullptr);
        if (req == 0) {
            continue;
        }
        std::vector<uint8_t> buf(req);
        auto* detail   = reinterpret_cast<PSP_DEVICE_INTERFACE_DETAIL_DATA_A>(buf.data());
        detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_A);
        SP_DEVINFO_DATA devData {};
        devData.cbSize = sizeof(devData);
        if (!SetupDiGetDeviceInterfaceDetailA(devs, &ifData, detail, req, &req, &devData)) {
            continue;
        }
        char instance[512] = {};
        SetupDiGetDeviceInstanceIdA(devs, &devData, instance, sizeof(instance), nullptr);
        char name[512] = {};
        SetupDiGetDeviceRegistryPropertyA(devs, &devData, SPDRP_FRIENDLYNAME, nullptr, reinterpret_cast<PBYTE>(name), sizeof(name), nullptr);
        char vidTag[16];
        std::snprintf(vidTag, sizeof(vidTag), "VID_%04X", kMozaVid);
        if (!std::strstr(instance, vidTag)) {
            continue;
        }
        if (fallback[0] == '\0') {
            std::strncpy(fallback, detail->DevicePath, sizeof(fallback) - 1);
        }
        if (std::strstr(name, "Base") || std::strstr(name, "base") || std::strstr(instance, "MI_00")) {
            std::strncpy(path, detail->DevicePath, pathSize - 1);
            path[pathSize - 1] = '\0';
            char text[600];
            std::snprintf(text, sizeof(text), "\nMOZA LED: base port \"%s\"", name);
            Log(text);
            found = true;
            break;
        }
    }
    SetupDiDestroyDeviceInfoList(devs);
    if (!found && fallback[0] != '\0') {
        std::strncpy(path, fallback, pathSize - 1);
        path[pathSize - 1] = '\0';
        Log("\nMOZA LED: using first Gudsen serial port");
        found = true;
    }
    return found;
}

void InitColors() {
    // Цвета полосы persistent: зелёный -> жёлтый -> красный по шкале
    for (int n = 0; n < kLedCount; ++n) {
        const float f        = static_cast<float>(n) / (kLedCount - 1);
        const uint8_t r      = static_cast<uint8_t>(255.0f * (f < 0.5f ? 2.0f * f : 1.0f));
        const uint8_t g      = static_cast<uint8_t>(255.0f * (f > 0.5f ? 2.0f * (1.0f - f) : 1.0f));
        const uint8_t rgb[3] = {r, g, 0};
        const uint8_t cmd[3] = {21, 0, static_cast<uint8_t>(n)};
        SendFrame(63, kDevBase, cmd, 3, rgb, 3);
    }
}

} // namespace

void Init() {
    if (sTried) {
        return;
    }
    sTried = true;
    char path[512];
    if (!FindBasePort(path, sizeof(path))) {
        Log("\nMOZA LED: base serial port not found");
        return;
    }
    sPort = CreateFileA(path, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (sPort == INVALID_HANDLE_VALUE) {
        Log("\nMOZA LED: base port busy (Pit House?) - LED disabled");
        return;
    }
    DCB dcb {};
    dcb.DCBlength = sizeof(dcb);
    GetCommState(sPort, &dcb);
    dcb.BaudRate     = CBR_115200;
    dcb.ByteSize     = 8;
    dcb.Parity       = NOPARITY;
    dcb.StopBits     = ONESTOPBIT;
    dcb.fBinary      = TRUE;
    dcb.fParity      = FALSE;
    dcb.fOutxCtsFlow = FALSE;
    dcb.fOutxDsrFlow = FALSE;
    dcb.fDtrControl  = DTR_CONTROL_DISABLE;
    dcb.fRtsControl  = RTS_CONTROL_DISABLE;
    dcb.fOutX        = FALSE;
    dcb.fInX         = FALSE;
    SetCommState(sPort, &dcb);
    COMMTIMEOUTS to {};
    to.ReadIntervalTimeout         = MAXDWORD;
    to.ReadTotalTimeoutConstant    = 0;
    to.ReadTotalTimeoutMultiplier  = 0;
    to.WriteTotalTimeoutConstant   = 50;
    to.WriteTotalTimeoutMultiplier = 0;
    SetCommTimeouts(sPort, &to);

    // Режим внешней телеметрии (legacy), цвета, яркость
    const uint8_t modeCmd[1] = {4};
    const uint8_t modeVal[1] = {1};
    SendFrame(63, kDevBase, modeCmd, 1, modeVal, 1);
    InitColors();
    const uint8_t brightCmd[2] = {20, 0};
    const uint8_t brightVal[1] = {80};
    SendFrame(63, kDevBase, brightCmd, 2, brightVal, 1);
    Log("\nMOZA LED: initialized");
}

void Update(float fraction) {
    if (sPort == INVALID_HANDLE_VALUE) {
        return;
    }
    const DWORD now = GetTickCount();
    if (now - sLastSend < 33) {
        return;
    }
    sLastSend = now;
    if (fraction < 0.0f) {
        fraction = 0.0f;
    }
    if (fraction > 1.0f) {
        fraction = 1.0f;
    }
    const int lit        = static_cast<int>(fraction * kLedCount + 0.5f);
    const uint32_t mask  = (1u << lit) - 1u;
    const uint8_t cmd[2] = {253, 222};
    SendValue(65, kDevBase, cmd, 2, mask, 4, false);
}

void Shutdown() {
    if (sPort != INVALID_HANDLE_VALUE) {
        const uint8_t cmd[2] = {253, 222};
        SendValue(65, kDevBase, cmd, 2, 0, 4, false);
        // Погасить полосу яркостью в 0 (persistent): без телеметрии она иначе
        // мигает; при следующем Init яркость восстанавливается
        const uint8_t brightCmd[2] = {20, 0};
        const uint8_t brightVal[1] = {0};
        SendFrame(63, kDevBase, brightCmd, 2, brightVal, 1);
        CloseHandle(sPort);
        sPort = INVALID_HANDLE_VALUE;
    }
    sTried = false;
}

bool Active() {
    return sPort != INVALID_HANDLE_VALUE;
}

} // namespace mozaled

#else

namespace mozaled {
void Init() {}
void Update(float) {}
void Shutdown() {}
bool Active() {
    return false;
}
} // namespace mozaled

#endif
