#pragma once
#include "core/common.h"
#include "io/FfbEffect.h"

// cFFBEF_bounce - толчок от удара (new 0xC).
class FfbBounce : public FfbEffect {
public:
    // 0x577C70 - GUID_Square, амплитуда и гейн force, 0.1 с
    explicit FfbBounce(int32 force);
    // 0x577DE0 - Stop, периодический эффект с огибающей и разовый Start; ошибки
    // SetParameters пишутся в лог.
    void Play(float force, float duration);
    // Покадровый отсчёт оставшегося времени толчка: устройство может не остановить
    // эффект по счётчику итераций, поэтому Stop зовёт игра.
    void Tick(float frameDt);

private:
    float mRemaining {}; // оставшееся время толчка, с; 0 - не играет
};

inline FfbBounce* gFfbBounce = nullptr; // 0x696D24
