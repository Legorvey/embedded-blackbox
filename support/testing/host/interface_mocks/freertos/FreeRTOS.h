#ifndef MOCK_FREERTOS_H
#define MOCK_FREERTOS_H

#include <stdint.h>

typedef int portMUX_TYPE;
typedef int BaseType_t;
typedef uint32_t TickType_t;
typedef uint32_t UBaseType_t;
typedef uint8_t StackType_t;

#define configTICK_RATE_HZ 1000U
#define tskNO_AFFINITY     (-1)

#define portMUX_INITIALIZER_UNLOCKED 0
#define taskENTER_CRITICAL(mux) ((void)(mux))
#define taskEXIT_CRITICAL(mux)  ((void)(mux))
#define pdPASS 1
#define pdFAIL 0
#define pdTRUE 1
#define pdFALSE 0
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))

#endif /* MOCK_FREERTOS_H */
