#pragma once
#include "core/common.h"

// LED-тахометр на руле Moza: шкала оборотов на светодиодной полосе базы.
// Протокол serial CDC-ACM базы (константы восстановлены проектом boxflat,
// GPL-3.0). Работает только на Windows; без базы Moza все вызовы пусты.
namespace mozaled {

// Найти и открыть serial-порт базы Moza, инициализировать полосу (режим
// внешней телеметрии, цвета, яркость). Идемпотентно.
void Init();
// fraction = обороты / красная зона [0,1]; зажигает шкалу LED (не чаще ~30 Гц)
void Update(float fraction);
// Погасить полосу и закрыть порт
void Shutdown();
// Порт базы открыт
bool Active();

} // namespace mozaled
