#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H
typedef enum {
    IDLE,
    PRE_CHARGING,
    CHARGING,
    STOP_CHARGING
} ChargingState;

void ChargingTask(void *pvParameters);
#endif
