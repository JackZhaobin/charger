
#include "state_machine.h"
#include "FreeRTOS.h"
#include "task.h"
#include "gd32c10x_can.h"
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include "ws2812_led.h"

#define OPTICAL_SWITCH_IO_PORT  GPIOC
#define OPTICAL_SWITCH_1        GPIO_PIN_9
#define OPTICAL_SWITCH_4        GPIO_PIN_6
#define HALL_SWITCH_IO_PORT     GPIOA
#define HALL_SWITCH_1           GPIO_PIN_4
#define HALL_SWITCH_4           GPIO_PIN_5
#define CAN_ID_EXTENDED         0x000C0103
#define CAN_ID                  CAN_ID_EXTENDED
#define SUCCESS                 0
#define FAILED                  1

ChargingState currentState = IDLE;
FlagStatus can0_receive_flag;
can_receive_message_struct g_receive_message;

extern uint8_t power_comm_flag;
extern int start_charging_flag;

extern uint8_t battery_percentage;
extern uint8_t battery_temperature;
extern uint8_t battery_voltage;
extern uint8_t battery_current;


int batteryPercentage()
{
    return (int)
    battery_percentage;
}

can_filter_init(&can_filter);


int batteryTemperature()
{
    return (int)
    battery_temperature;
}


int batteryVoltage()
{
    return (int)
    battery_voltage;
}


int batteryCurrent()
{
    return (int)
    battery_current;
}


bool checkBatteryStatus()
{
    if (power_comm_flag == 1)
        return true; // 假设电池符合要求

    else 
        return false;
}


bool isHallSwitchActivated()
{
    // 检查霍尔开关
    if (((gpio_input_bit_get(HALL_SWITCH_IO_PORT, HALL_SWITCH_1) == 0) ||
         (gpio_input_bit_get (HALL_SWITCH_IO_PORT, HALL_SWITCH_4)) == 0)) {
        return true;
    }
    else {
        return false;
    }
}


bool isOpticalSwitchActivated()
{
    // 检查光电开关
    if ((gpio_input_bit_get(OPTICAL_SWITCH_IO_PORT, OPTICAL_SWITCH_1) &gpio_input_bit_get(OPTICAL_SWITCH_IO_PORT, OPTICAL_SWITCH_4)) ==
         1) {
        return true;
    }
    else {
        return false;
    }
}


bool isCableConnected()
{
    // 检测是否连接了充电线缆 pc6
    return false;

//    if ((gpio_input_bit_get(OPTICAL_SWITCH_IO_PORT, OPTICAL_SWITCH_1) &gpio_input_bit_get(OPTICAL_SWITCH_IO_PORT, OPTICAL_SWITCH_4)) ==
//         1) {
//        return true;
//    }
//    else {
//        return false;
//    }
}


// CAN数据发送函数
int can_send_message(uint32_t can_id, uint8_t data_length, 
    uint8_t command_code, uint8_t parameters)
{
    can_trasnmit_message_struct tx_message;

    // Set up the CAN message with extended ID and data length
    tx_message.tx_sfid = 0;                         // Set standard ID to 0 since we're using an extended ID
    tx_message.tx_efid = can_id;                    // Set the extended (29-bit) ID
    tx_message.tx_ff = CAN_FF_EXTENDED;             // Set frame format to extended
    tx_message.tx_ft = CAN_FT_DATA;                 // Set frame type to data
    tx_message.tx_dlen = data_length;               // Set data length
    tx_message.fd_flag = CAN_FDF_CLASSIC;           // Force Classic CAN

    // Set command and parameter bytes as per protocol
    tx_message.tx_data[0] = command_code;
    tx_message.tx_data[1] = 0x00;                   // Reserved byte per the example you provided

    if (data_length > 2) {
        tx_message.tx_data[2] = parameters;
    }

    // Transmit the message
    uint8_t mailbox = can_message_transmit(CAN0, &tx_message);

    if (mailbox == CAN_NOMAILBOX) {
        printf("Failed to find empty mailbox for transmission\r\n");
        return FAILED;
    }
    else {
        printf("Sent CAN message: Extended ID=0x%X, DLC=%d, Command=0x%X, Parameters=0x%X\r\n",
             
            can_id, data_length, command_code, parameters);
        return SUCCESS;
    }
}


/**
 * @brief Send CAN command with specified DLC
 * @param command_code: Two bytes command code
 * @param parameters: Two bytes parameters
 * @param dlc: Data length code (2 for read commands, 4 for set commands)
 * @return SUCCESS or FAILED
 */
int can_send_command(uint16_t command_code, uint16_t parameters, uint8_t dlc)
{
    can_trasnmit_message_struct tx_message = {
        0
    };

    // Configure message
    tx_message.tx_efid = CAN_ID_EXTENDED;
    tx_message.tx_ff = CAN_FF_EXTENDED;
    tx_message.tx_ft = CAN_FT_DATA;
    tx_message.tx_dlen = dlc;
    tx_message.fd_flag = CAN_FDF_CLASSIC;

    // Set data bytes according to protocol format
    tx_message.tx_data[1] = (command_code >> 8) & 0xFF; // Command high byte
    tx_message.tx_data[0] = command_code & 0xFF;    // Command low byte

    if (dlc > 2) {
        tx_message.tx_data[3] = (parameters >> 8) & 0xFF; // Parameters low byte
        tx_message.tx_data[2] = parameters & 0xFF;  // Parameters high byte
    }

    // Transmit message
    uint8_t mailbox = can_message_transmit(CAN0, &tx_message);

    if (mailbox == CAN_NOMAILBOX) {
        printf("Command 0x%04X failed: No mailbox available\r\n", 
            command_code);
        return FAILED;
    }

    // Print different messages based on DLC
    if (dlc > 2) {
        printf("Sent command: 0x%04X, parameters: 0x%04X\r\n", 
            command_code, parameters);
    }
    else {
        printf("Sent read command: 0x%04X\r\n", command_code);
    }

    return SUCCESS;
}


// default: 0 touch: 1
bool CheckOpticalSwitch(void)
{
    return gpio_input_bit_get(OPTICAL_SWITCH_IO_PORT, 
        OPTICAL_SWITCH_1) &gpio_input_bit_get(OPTICAL_SWITCH_IO_PORT, 
        OPTICAL_SWITCH_4);
}


bool CheckHallSwitch(void)
{
    return gpio_input_bit_get(HALL_SWITCH_IO_PORT, 
        HALL_SWITCH_1) &gpio_input_bit_get(HALL_SWITCH_IO_PORT, 
        HALL_SWITCH_4);
}


void controlRelay(bool activate)
{
    if (activate) {
        gpio_bit_set(GPIOB, GPIO_PIN_14);
        gpio_bit_set(GPIOB, GPIO_PIN_15);           // 激活继电器 open pb14 and pb15
    }
    else {
        gpio_bit_reset(GPIOB, GPIO_PIN_14);
        gpio_bit_reset(GPIOB, GPIO_PIN_15);         // 关闭继电器 close pb14 and pb15
    }
}


int sendPSUConfig(uint16_t voltage, uint16_t current)
{
    int ret;

    ret = can_send_command(0x0020, voltage, 4);

    if (ret != SUCCESS)
        return FAILED;

    ret = can_send_command(0x0030, current, 4);

    if (ret != SUCCESS)
        return FAILED;

    return SUCCESS;
}


uint16_t readCurrent(void)
{
    can_send_command(0x0061, 0, 2);
    uint8_t i = 0;

    /* CAN0 receive data correctly, the received data is printed */
    if (SET == can0_receive_flag) {
        can0_receive_flag = RESET;
//        printf("can0 receive data:");
//
//        for (i = 0; i < g_receive_message.rx_dlen; i++) {
//            printf(" %02x", g_receive_message.rx_data[i]);
//        }
//
//        printf("\r\n");
        // 按字节拼接，并取反字节序
        uint16_t current_value =
             (g_receive_message.rx_data[3] << 8) | g_receive_message.rx_data[2];

        // 除以100得到实际电流
        return current_value / 100;
    }
    can_send_command(0x0040, 0, 2);
    if (SET == can0_receive_flag) {
        can0_receive_flag = RESET;
        printf("can0 receive FAULT_STATUS:");

        for (i = 0; i < g_receive_message.rx_dlen; i++) {
            printf(" %02x", g_receive_message.rx_data[i]);
        }

        printf("\r\n");
		if(g_receive_message.rx_data[2]!=0 || 
			g_receive_message.rx_data[3] != 0)
			{
				set_ws2812_color(0, 255, 255);
			}
    }

    return 0xffff;
}


uint16_t readTemperature(void)
{
    can_send_command(0x0062, 0, 2);
    uint8_t i = 0;

    /* CAN0 receive data correctly, the received data is printed */
    if (SET == can0_receive_flag) {
        can0_receive_flag = RESET;
        printf("can0 receive data:");

        for (i = 0; i < g_receive_message.rx_dlen; i++) {
            printf(" %02x", g_receive_message.rx_data[i]);
        }

        printf("\r\n");
        // 按字节拼接，并取反字节序
        uint16_t temperature =
             (g_receive_message.rx_data[3] << 8) | g_receive_message.rx_data[2];

        // 除以100得到实际电流
        return temperature / 10;
    }

    return 0xffff;
}


void controlFans(bool activate)
{
    if (activate) {
        gpio_bit_set(GPIOB, GPIO_PIN_12);
        gpio_bit_set(GPIOB, GPIO_PIN_13);           // 激活继电器 open pb14 and pb15
    }
    else {
        gpio_bit_reset(GPIOB, GPIO_PIN_12);
        gpio_bit_reset(GPIOB, GPIO_PIN_13);         // 关闭继电器 close pb14 and pb15
    }
}


void startCharging()
{
    int ret;

    // 配置PSU参数并启动继电器
    // 设定54V，8A
    controlRelay(1);
    controlFans(1);
    ret = sendPSUConfig(5600, 650);                     // 电压54V=54000mV，电流8A=8000mA
	set_ws2812_color(255, 0, 255);

    if (ret != SUCCESS)
        return;

    // 监控电流实时状态
    while (isHallSwitchActivated() && isOpticalSwitchActivated()) {
        if (batteryPercentage() == 100)
            return;

        uint16_t current = readCurrent();           // 读取PSU的电流状态
		if(current == 0xffff) {
			
			set_ws2812_color(0, 255, 255);
			while(current == 0xffff){
				current = readCurrent();
			}
			return;
		}
        printf("charging current: %d\r\n", current);
        printf("battery percent:%d, temperature:%d, voltage:%d, current: %d\r\n",
             
            batteryPercentage(), 
            batteryTemperature(), batteryVoltage(), batteryCurrent());

        if (current <= 4) { // 当电流降低到2A时
            // 抬高电压至56.5V
            sendPSUConfig(5730, 600);                   // 电压56.5V=56500mV，电流仍然为8A
        }

        // 可以添加一些延时，避免过于频繁地查询
        vTaskDelay(1000);                           // 每1秒检查一次
    }

    power_comm_flag = 0;                            //触电断开，重置通信标记。
}

void fullCharging()
{
    int ret;

    // 配置PSU参数并启动继电器
    // 设定54V，8A
    controlRelay(1);
    controlFans(1);
    ret = sendPSUConfig(5600, 300);                     // 电压54V=54000mV，电流8A=8000mA
	set_ws2812_color(255, 0, 255);

    if (ret != SUCCESS)
        return;

    // 监控电流实时状态
    while (isHallSwitchActivated() && isOpticalSwitchActivated()) {

        uint16_t current = readCurrent();           // 读取PSU的电流状态
		if(current == 0xffff) {
			
			set_ws2812_color(0, 255, 255);
			while(current == 0xffff){
				current = readCurrent();
			}
			return;
		}
        printf("charging current: %d\r\n", current);
        printf("battery percent:%d, temperature:%d, voltage:%d, current: %d\r\n",
            batteryPercentage(), 
            batteryTemperature(), batteryVoltage(), batteryCurrent());

        // 可以添加一些延时，避免过于频繁地查询
        vTaskDelay(1000);                           // 每1秒检查一次
    }

    power_comm_flag = 0;                            //触电断开，重置通信标记。
}


void stopCharging()
{
    printf("switch disconnected, stop charging...\r\n");
    // 停止继电器
    controlRelay(0);
    controlFans(0);
    start_charging_flag = 0;
    set_ws2812_color(0, 20, 255);
}


void pre_charging_handler(void)
{
    // 配置PSU参数并启动继电器
    // 设定54V，8A
    controlRelay(1);
    controlFans(1);
	set_ws2812_color(255, 255, 0);
    sendPSUConfig(5300, 300);
}


// 任务：管理状态机
void ChargingTask(void * pvParameters)
{
    printf("ChargingTask start\r\n");

    while (1) {
        switch (currentState)
        {
            case IDLE:
                // 检测外接线缆或开关触发
//                printf("%d %d", isHallSwitchActivated(), 
//                    isOpticalSwitchActivated());

                if ((isHallSwitchActivated() && isOpticalSwitchActivated())) {
                    printf("switch open...\r\n");

					if (batteryPercentage() == 100 && power_comm_flag == 1) {
						fullCharging();
					}
                    if (power_comm_flag == 1) {
                        currentState = CHARGING;
                    }
                    else {
                        printf("no communication, precharging...\r\n");
                        currentState = PRE_CHARGING;
                    }

                }

                break;

            case PRE_CHARGING:
                // 红外通信检测电池类型
                if (checkBatteryStatus()) {
                    printf("communication start charging\r\n");
                    currentState = CHARGING;
                }
                else {
                    if (isHallSwitchActivated() &&
                         isOpticalSwitchActivated()) {
                        printf("precharging handle...\r\n");
                        pre_charging_handler();
                    }
                    else {
                        printf("disconnect enter idle...\r\n");
                        stopCharging();
                        currentState = IDLE;
                    }

                    vTaskDelay(1000);
                }

                break;

            case CHARGING:
                // 通过CAN总线启动充电
                startCharging();
                // 检测是否需要停止充电
                currentState = STOP_CHARGING;
                break;

            case STOP_CHARGING:
                // 停止充电
                stopCharging();

                if (!isCableConnected()) {
                    currentState = IDLE;
                }

                break;
        }

        vTaskDelay(50);                             // 延时，避免过于频繁地执行任务
    }
}


