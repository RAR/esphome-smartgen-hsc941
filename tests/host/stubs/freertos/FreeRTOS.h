#pragma once
#include <unistd.h>
#include <cstdint>
typedef void *SemaphoreHandle_t; typedef void *TaskHandle_t; typedef void *QueueHandle_t;
typedef int BaseType_t; typedef unsigned UBaseType_t;
#define pdTRUE 1
#define pdPASS 1
#define pdFAIL 0
#define portMAX_DELAY 0xffffffff
#define tskNO_AFFINITY 0x7fffffff
#define pdMS_TO_TICKS(x) (x)
inline SemaphoreHandle_t xSemaphoreCreateMutex() { return (void *) 1; }
inline int xSemaphoreTake(SemaphoreHandle_t, uint32_t) { return pdTRUE; }
inline int xSemaphoreGive(SemaphoreHandle_t) { return pdTRUE; }
inline void vTaskDelay(uint32_t ms) { usleep(ms * 1000); }
inline int xTaskCreatePinnedToCore(void (*)(void *), const char *, int, void *, int, TaskHandle_t *, int) { return pdFAIL; }
inline void xTaskNotifyGive(TaskHandle_t) {}
inline TaskHandle_t xTaskGetCurrentTaskHandle() { return nullptr; }
inline uint32_t ulTaskNotifyTake(int, uint32_t) { return 0; }
inline QueueHandle_t xQueueCreate(unsigned, unsigned) { return nullptr; }
inline int xQueueSend(QueueHandle_t, const void *, uint32_t) { return 0; }
inline int xQueueReceive(QueueHandle_t, void *, uint32_t) { return 0; }
