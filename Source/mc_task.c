#include "mc_task.h"
#include "anticogging.h"
#include "calibration.h"
#include "can.h"
#include "controller.h"
#include "encoder.h"
#include "foc.h"
#include "pwm_curr.h"
#include "usr_config.h"
#include "util.h"
#include <math.h>
#include <string.h>
#include "temperature.h"


volatile tMCStatusword StatuswordNew;
volatile tMCStatusword StatuswordOld;
;

#define CHARGE_BOOT_CAP_MS    10
#define CHARGE_BOOT_CAP_TICKS (uint16_t)((PWM_FREQUENCY * CHARGE_BOOT_CAP_MS) / 1000)
static uint16_t mChargeBootCapDelay = 0;

volatile uint8_t  MotorTemperature=0;

static void exit_state(void);
static void led_act_loop(void);

void MCT_high_frequency_task(void)
{
	
}

void MCT_safety_task(void)
{
    watch_dog_feed();
}

void MCT_low_priority_task(void)
{
    // State check
	
//    led_act_loop();
}

static void led_act_loop(void)
{
    static uint16_t tick       = 0;
    static uint32_t tick_100Hz = 0;

    // 100Hz
    if (get_ms_since(tick_100Hz) < 10) {
        return;
    }
    tick_100Hz = SystickCount;

//    switch (mFSM.state) 
//			{
//    case 0:
//        if (tick == 0) {
//            LED0_ACT_SET();
//        } else if (tick == 10) {
//            LED0_ACT_RESET();
//        } else if (tick > 100) {
//            tick = 0xFFFF;
//        }
//        break;

//    case RUN:
//        if (tick == 0) {
//            LED0_ACT_SET();
//        } else if (tick == 10) {
//            LED0_ACT_RESET();
//        } else if (tick == 20) {
//            LED0_ACT_SET();
//        } else if (tick == 30) {
//            LED0_ACT_RESET();
//        } else if (tick > 100) {
//            tick = 0xFFFF;
//        }
//        break;

//    case CALIBRATION:
//        if (tick == 0) {
//            LED0_ACT_SET();
//        } else if (tick == 10) {
//            LED0_ACT_RESET();
//        } else if (tick == 20) {
//            LED0_ACT_SET();
//        } else if (tick == 30) {
//            LED0_ACT_RESET();
//        } else if (tick == 40) {
//            LED0_ACT_SET();
//        } else if (tick == 50) {
//            LED0_ACT_RESET();
//        } else if (tick > 150) {
//            tick = 0xFFFF;
//        }
//        break;

//    case ANTICOGGING:
//        if (tick == 0) {
//            LED0_ACT_SET();
//        } else if (tick == 10) {
//            LED0_ACT_RESET();
//        } else if (tick == 20) {
//            LED0_ACT_SET();
//        } else if (tick == 30) {
//            LED0_ACT_RESET();
//        } else if (tick == 40) {
//            LED0_ACT_SET();
//        } else if (tick == 50) {
//            LED0_ACT_RESET();
//        } else if (tick == 60) {
//            LED0_ACT_SET();
//        } else if (tick == 70) {
//            LED0_ACT_RESET();
//        } else if (tick > 200) {
//            tick = 0xFFFF;
//        }
//        break;

//    default:
//        break;
//    }

    tick++;
}
