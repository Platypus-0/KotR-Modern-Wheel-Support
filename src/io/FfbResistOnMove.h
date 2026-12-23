#pragma once
#include "core/common.h"
#include "io/FfbEffect.h"

// cFFBEF_ResistOnMove - сопротивление руля на ходу (new 0xC). Сила постоянной
// величины, которую считает игра от скорости поворота руля: device-side демпфер
// воспроизводят не все рули. Эффект играет непрерывно (нулевая сила вместо
// остановки), сила обновляется покадрово.
class FfbResistOnMove : public FfbEffect {
public:
    FfbResistOnMove();
    // Сила x10000, гистерезис 5%.
    void SetForce(float force);
};

inline FfbResistOnMove* gFfbResistOnMove = nullptr; // 0x696D18
