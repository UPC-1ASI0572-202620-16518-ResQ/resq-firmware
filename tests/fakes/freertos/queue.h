#pragma once
#include <cstddef>
using QueueHandle_t = void*;
inline QueueHandle_t xQueueCreate(int, std::size_t) { return nullptr; }
inline int xQueueSend(QueueHandle_t, const void*, int) { return 0; }
inline int xQueueReceive(QueueHandle_t, void*, unsigned long) { return 0; }
inline void xQueueOverwrite(QueueHandle_t, const void*) {}
inline void vQueueDelete(QueueHandle_t) {}
