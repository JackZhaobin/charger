
#include "main.h"
#include "mc_task.h"
#include "usr_config.h"
#include "feetech_servo.h"
#include "inspire_servo.h"
#include "i2c.h"
#include "ws2812_led.h"
#include "gd32c10x.h"
#include <stdio.h>
#include "gd32c10x_gpio.h"
#include "gd32c10x_usart.h"
#include "FreeRTOS.h"
#include "task.h"
#include "state_machine.h"

volatile uint32_t SystickCount = 0;


static void RCU_init(void)
{
    rcu_periph_clock_enable(RCU_AF);

    /* enable GPIO clock */
    rcu_periph_clock_enable(RCU_GPIOA);
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_GPIOC);

    /* enable TIMER clock */
    rcu_periph_clock_enable(RCU_TIMER0);
    rcu_periph_clock_enable(RCU_TIMER1);

    /* enable DMA0 clock */
    rcu_periph_clock_enable(RCU_DMA0);

    /* enable uart0 clock */
    rcu_periph_clock_enable(RCU_USART0);

    /* enable uart3 clock */
    rcu_periph_clock_enable(RCU_UART3);

    // Enable CAN0 clock
    rcu_periph_clock_enable(RCU_CAN0);
    // rcu_periph_clock_enable(RCU_CAN1);
}


static void GPIO_init(void)
{
    // LEDR �ƴ�
    //    gpio_bit_set(GPIOB, GPIO_PIN_15);
    // gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_10MHZ, GPIO_PIN_8);
    // gpio_init(GPIOA, GPIO_MODE_OUT_PP, GPIO_OSPEED_10MHZ, GPIO_PIN_9);
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_10MHZ, GPIO_PIN_10);
    // gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_10MHZ, GPIO_PIN_15);
    // 	// LEDG
    // gpio_bit_set(GPIOB, GPIO_PIN_14);
    // gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_10MHZ, GPIO_PIN_14);
    // 	// LEDB
    // gpio_bit_set(GPIOB, GPIO_PIN_13);
    // gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_10MHZ, GPIO_PIN_13);
    /* UART0 debug*/
    gpio_pin_remap_config(GPIO_USART0_REMAP, ENABLE);
    gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_6);
    gpio_init(GPIOB, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_7);

    // 2. 配置光电以及霍尔开关引脚为输入模式
    // gpio_init(OPTICAL_SWITCH_IO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, OPTICAL_SWITCH_1);
    // gpio_init(OPTICAL_SWITCH_IO_PORT, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, OPTICAL_SWITCH_4);

	// can0
    gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_12); // CAN0_TX on PA12
    gpio_init(GPIOA, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_11); // CAN0_RX on PA11

    // /* UART1 485ͨ��*/
    // 	gpio_init(GPIOA, GPIO_MODE_OUT_PP,GPIO_OSPEED_MAX, GPIO_PIN_4);
    // gpio_bit_reset(GPIOA, GPIO_PIN_4);
    // gpio_init(GPIOA, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2);
    // gpio_init(GPIOA, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_3);
    //     /* UART2 ���Ʒ��ض��*/
    // gpio_init(GPIOB, GPIO_MODE_AF_OD, GPIO_OSPEED_50MHZ, GPIO_PIN_10);
    // gpio_init(GPIOB, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_11);
    // UART3 init
    gpio_init(GPIOC, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_10);
    gpio_init(GPIOC, GPIO_MODE_IPU, GPIO_OSPEED_50MHZ, GPIO_PIN_11);
	//relay
    gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_14 | GPIO_PIN_15);

	//fans
    gpio_init(GPIOB, GPIO_MODE_OUT_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_12 | GPIO_PIN_13);

}

//static void DMA0_init(void)
//{
//    /* ADC_DMA_channel configuration */
//    dma_parameter_struct dma_data_parameter;
//
//    /* deinitialize DMA channel1 (USART2 rx) */
//    dma_deinit(DMA0, DMA_CH2);
//    usart_flag_clear(USART2, USART_FLAG_RBNE);
//    usart_dma_receive_config(USART2, USART_DENR_ENABLE);
//    dma_struct_para_init(&dma_data_parameter);
//    dma_data_parameter.direction = DMA_PERIPHERAL_TO_MEMORY;
//    //		dma_data_parameter.memory_addr  = (uint32_t)&U2_Rx_Buf;
//    dma_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
//    dma_data_parameter.memory_width = DMA_MEMORY_WIDTH_8BIT;
//    dma_data_parameter.number = 0x08;
//    dma_data_parameter.periph_addr = (uint32_t) &USART_DATA(USART2);
//    dma_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
//    dma_data_parameter.periph_width = DMA_PERIPHERAL_WIDTH_8BIT;
//    dma_data_parameter.priority = DMA_PRIORITY_ULTRA_HIGH;
//    dma_init(DMA0, DMA_CH2, &dma_data_parameter);
//    /* configure DMA mode */
//    dma_circulation_enable(DMA0, DMA_CH2);
//    /* enable DMA channel1 */
//    dma_channel_enable(DMA0, DMA_CH2);
//}

static void TIMER0_init(void)
{
    timer_parameter_struct timer_initpara;
    timer_oc_parameter_struct timer_ocinitpara;
    // timer_break_parameter_struct timer_breakpara;

    timer_deinit(TIMER0);
    timer_struct_para_init(&timer_initpara);
    timer_initpara.prescaler = 0;
    timer_initpara.alignedmode = TIMER_COUNTER_EDGE;
    timer_initpara.counterdirection = TIMER_COUNTER_UP;
    timer_initpara.period = 170;
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;
    timer_initpara.repetitioncounter = 0;
    timer_init(TIMER0, &timer_initpara);

    timer_channel_output_struct_para_init(&timer_ocinitpara);
    timer_ocinitpara.outputstate = TIMER_CCX_ENABLE;
    timer_ocinitpara.outputnstate = TIMER_CCXN_ENABLE;
    timer_ocinitpara.ocpolarity = TIMER_OC_POLARITY_HIGH;
    timer_ocinitpara.ocnpolarity = TIMER_OCN_POLARITY_HIGH;
    timer_ocinitpara.ocidlestate = TIMER_OC_IDLE_STATE_HIGH;
    timer_ocinitpara.ocnidlestate = TIMER_OCN_IDLE_STATE_HIGH;

    timer_channel_output_config(TIMER0, TIMER_CH_2, &timer_ocinitpara);
    // 配置 T1H 和 T0H 的占空比
    uint32_t T1H_pulse = (timer_initpara.period + 1) * 80 / 100; // 80% 高电平
    uint32_t T0H_pulse = (timer_initpara.period + 1) * 20 / 100; // 20% 高电平

    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_2, T1H_pulse); // 设置 T1H
    timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_2, T0H_pulse); // 设置 T0H

    //timer_channel_output_pulse_value_config(TIMER0, TIMER_CH_2, 0);
    timer_channel_output_mode_config(TIMER0, TIMER_CH_2, TIMER_OC_MODE_PWM1);
    timer_channel_output_shadow_config(TIMER0, TIMER_CH_2, TIMER_OC_SHADOW_ENABLE);

    /* TIMER0 primary output enable */
    timer_primary_output_config(TIMER0, ENABLE);
    timer_dma_enable(TIMER0, TIMER_DMA_CH2D);
    /* TIMER0 counter enable */
    timer_enable(TIMER0);
}


static void dma_tim_config(void)
{
    /* ADC_DMA_channel configuration */
    dma_parameter_struct dma_data_parameter;

    /* ADC DMA_channel configuration */
    dma_deinit(DMA0, DMA_CH5);

    /* initialize DMA single data mode */
    dma_data_parameter.periph_addr = (uint32_t) (&TIMER_CH2CV(TIMER0));
    dma_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE;
    dma_data_parameter.memory_addr = (uint32_t) (ws2812_rgb_buf);
    dma_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE;
    dma_data_parameter.periph_width = DMA_PERIPHERAL_WIDTH_16BIT;
    dma_data_parameter.memory_width = DMA_MEMORY_WIDTH_16BIT;
    dma_data_parameter.direction = DMA_MEMORY_TO_PERIPHERAL;
    dma_data_parameter.number = (WS2812_NUM + 40) * 24;
    dma_data_parameter.priority = DMA_PRIORITY_ULTRA_HIGH;
    dma_init(DMA0, DMA_CH5, &dma_data_parameter);

    dma_circulation_disable(DMA0, DMA_CH5);
    dma_interrupt_enable(DMA0, DMA_CH5, DMA_INT_FTF);

    /* enable DMA channel */
    dma_channel_enable(DMA0, DMA_CH5);
}

//static void TIMER1_init(void)
//{
//    // TIMER1CLK = SystemCoreClock/60000 = 2KHz, the period is 500 us
//    timer_parameter_struct timer_initpara;
//    // timer_oc_parameter_struct timer_ocintpara;
//
//    timer_deinit(TIMER1);
//    timer_struct_para_init(&timer_initpara);
//    timer_initpara.prescaler = 0;
//    timer_initpara.alignedmode = TIMER_COUNTER_EDGE;
//    timer_initpara.counterdirection = TIMER_COUNTER_UP;
//    timer_initpara.period = 60000;
//    timer_initpara.clockdivision = TIMER_CKDIV_DIV1;
//    timer_init(TIMER1, &timer_initpara);
//
//    /* enable the TIMER interrupt */
//    timer_interrupt_flag_clear(TIMER1, TIMER_INT_FLAG_UP);
//    timer_interrupt_enable(TIMER1, TIMER_INT_UP);
//
//    timer_enable(TIMER1);
//}

void UART0_init(uint32_t baudrate)
{
    /* UART0 configure */
    usart_deinit(USART0);
    usart_word_length_set(USART0, USART_WL_8BIT);
    usart_stop_bit_set(USART0, USART_STB_1BIT);
    usart_baudrate_set(USART0, baudrate);
    usart_receive_config(USART0, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE);

    //    /* enable the UART0 Rx interrupt */
    usart_interrupt_flag_clear(USART0, USART_INT_FLAG_RBNE);
    usart_interrupt_enable(USART0, USART_INT_RBNE);

    usart_enable(USART0);
}


void UART2_init(uint32_t baudrate)
{
    /* UART0 configure */
    usart_deinit(USART2);
    usart_word_length_set(USART2, USART_WL_8BIT);
    usart_stop_bit_set(USART2, USART_STB_1BIT);
    usart_baudrate_set(USART2, baudrate);
    usart_receive_config(USART2, USART_RECEIVE_ENABLE);
    usart_transmit_config(USART2, USART_TRANSMIT_ENABLE);

    usart_interrupt_enable(USART2, USART_INT_RBNE); /* ʹ�ܴ���0�����ж� */
    usart_interrupt_enable(USART2, USART_INT_IDLE); /* ʹ�ܴ���0�����ж� */
    usart_enable(USART2);
}


void UART3_init(uint32_t baudrate)
{
    /* UART3 configure */
    usart_deinit(UART3);
    usart_word_length_set(UART3, USART_WL_8BIT);
    usart_stop_bit_set(UART3, USART_STB_1BIT);
    usart_baudrate_set(UART3, baudrate);
    usart_receive_config(UART3, USART_RECEIVE_ENABLE);
    usart_transmit_config(UART3, USART_TRANSMIT_ENABLE);

    usart_interrupt_enable(UART3, USART_INT_RBNE);  /* ʹ�ܴ���0�����ж� */
    usart_interrupt_enable(UART3, USART_INT_IDLE);  /* ʹ�ܴ���0�����ж� */
    usart_enable(UART3);
}


//static void LOCK_pins(void)
//{
//    // LED ACT PC13
//    gpio_pin_lock(GPIOB, GPIO_PIN_9);
//
//    // ADC
//    gpio_pin_lock(GPIOA, GPIO_PIN_0);
//    gpio_pin_lock(GPIOA, GPIO_PIN_1);
//    gpio_pin_lock(GPIOA, GPIO_PIN_2);
//    gpio_pin_lock(GPIOA, GPIO_PIN_3);
//    gpio_pin_lock(GPIOA, GPIO_PIN_4);
//
//    // PWM
//    // gpio_pin_lock(GPIOA, GPIO_PIN_8);
//    // gpio_pin_lock(GPIOA, GPIO_PIN_9);
//    // gpio_pin_lock(GPIOA, GPIO_PIN_10);
//    // gpio_pin_lock(GPIOB, GPIO_PIN_13);
//    // gpio_pin_lock(GPIOB, GPIO_PIN_14);
//    // gpio_pin_lock(GPIOB, GPIO_PIN_15);
//    // CAN0
//    gpio_pin_lock(GPIOA, GPIO_PIN_11);
//    gpio_pin_lock(GPIOA, GPIO_PIN_12);
//
//    // SPI2
//    // gpio_pin_lock(GPIOA, GPIO_PIN_15);
//    // gpio_pin_lock(GPIOB, GPIO_PIN_3);
//    // gpio_pin_lock(GPIOB, GPIO_PIN_4);
//    // gpio_pin_lock(GPIOB, GPIO_PIN_5);
//    // UART0
//    //    gpio_pin_lock(GPIOB, GPIO_PIN_6);
//    //    gpio_pin_lock(GPIOB, GPIO_PIN_7);
//}


static void NVIC_init(void)
{
    nvic_priority_group_set(NVIC_PRIGROUP_PRE4_SUB0);

    // ADC01 insert convert complete interrupt NVIC
    //    NVIC_SetPriority(ADC0_1_IRQn, 1);
    //    NVIC_EnableIRQ(ADC0_1_IRQn);
    // TIM1 interrupt NVIC
    //    NVIC_SetPriority(TIMER1_IRQn, 2);
    //    NVIC_EnableIRQ(TIMER1_IRQn);
    // CAN0 Rx interrupt NVIC
    NVIC_SetPriority(CAN0_RX0_IRQn, 1);
    NVIC_EnableIRQ(CAN0_RX0_IRQn);

    // UART0 Rx interrupt NVIC
    NVIC_SetPriority(USART0_IRQn, 3);
    NVIC_EnableIRQ(USART0_IRQn);
    // USART2
    // NVIC_SetPriority(USART2_IRQn, 1);
    // NVIC_EnableIRQ(USART2_IRQn);
    // USART3
    NVIC_SetPriority(UART3_IRQn, 0);
    NVIC_EnableIRQ(UART3_IRQn);
}


//static void WATCH_DOG_init(void)
//{
//    /* enable IRC40K */
//    rcu_osci_on(RCU_IRC40K);
//
//    /* wait till IRC40K is ready */
//    while (SUCCESS != rcu_osci_stab_wait(RCU_IRC40K)) {
//    }
//
//    /* confiure FWDGT counter clock: 40KHz(IRC40K) / 32 = 5000 Hz  0.2ms*/
//    fwdgt_config(10000, FWDGT_PSC_DIV8);            // 10 ms
//}


static void CAN0_init(int baudrate)
{
    can_parameter_struct can_parameter;

    can_interrupt_disable(CAN0, CAN_INTEN_RFNEIE0);
    can_deinit(CAN0);

    // Reset CAN peripheral
    CAN_CTL(CAN0) |= CAN_CTL_SWRST;

    while ((CAN_CTL(CAN0) &CAN_CTL_SWRST) != 0)
        ; // reset bit is set to zero after reset

    while ((CAN_STAT(CAN0) &CAN_STAT_SLPWS) == 0)
        ; // should be in sleep mode after reset

    can_struct_para_init(CAN_INIT_STRUCT, &can_parameter);
    can_parameter.working_mode = CAN_NORMAL_MODE;
    can_parameter.auto_retrans = ENABLE;
    can_parameter.auto_bus_off_recovery = ENABLE;
    can_parameter.auto_wake_up = DISABLE;
    can_parameter.rec_fifo_overwrite = DISABLE;
    can_parameter.trans_fifo_order = ENABLE;
    can_parameter.time_triggered = DISABLE;

    int brp, seg1, seg2, sjw;

    switch ((tCanBaudrate)
    baudrate)
    {
        case CAN_BAUDRATE_250K:
            brp = 24;
            seg1 = 5;
            seg2 = 4;
            sjw = 4;
            break;

        case CAN_BAUDRATE_500K:
            brp = 8;
            seg1 = 8;
            seg2 = 6;
            sjw = 4;
            break;

        case CAN_BAUDRATE_800K:
            brp = 5;
            seg1 = 9;
            seg2 = 5;
            sjw = 4;
            break;

        case CAN_BAUDRATE_1000K:
            brp = 4;
            seg1 = 10;
            seg2 = 4;
            sjw = 4;
            break;

        default:
            // 500K
            brp = 8;
            seg1 = 8;
            seg2 = 6;
            sjw = 4;
            break;
    }

    can_parameter.prescaler = brp;
    can_parameter.resync_jump_width = sjw - 1;
    can_parameter.time_segment_1 = seg1 - 1;
    can_parameter.time_segment_2 = seg2 - 1;
    can_init(CAN0, &can_parameter);
    // can_filter_parameter_struct can_filter;

    /* initialize filter */
    can1_filter_start_bank(14);
    can_filter_mask_mode_init(0, 0, CAN_EXTENDED_FIFO0, 0);
    can_filter_mask_mode_init(0, 0, CAN_STANDARD_FIFO0, 0);

    /* enable can receive FIFO0 not empty interrupt */
    can_interrupt_enable(CAN0, CAN_INTEN_RFNEIE0);
}


void Touch_check(void)
{
    if (gpio_input_bit_get(GPIOB, GPIO_PIN_12) == 0)
        RED_LED;
    else 
        OFF_LED;
}


void toggle_LED(void)
{
    if (gpio_input_bit_get(GPIOA, GPIO_PIN_8)) {
        gpio_bit_reset(GPIOA, GPIO_PIN_8);          // 设置 PA13 为低电平
    }
    else {
        gpio_bit_set(GPIOA, GPIO_PIN_8);            // 设置 PA13 为高电平
    }
}


// UART3 数据发送函数
void uart3_send_data(uint8_t * data, uint16_t length)
{
    for (uint16_t i = 0; i < length; i++) {
        usart_data_transmit(UART3, data[i]);

        // 等待发送完成
        while (usart_flag_get(UART3, USART_FLAG_TBE) == RESET)
            ;
    }
}


#define UART3_RX_BUFFER_SIZE    5 // 定义接收缓冲区大小
// 接收缓冲区
uint8_t uart3_rx_buffer[UART3_RX_BUFFER_SIZE];
volatile uint8_t uart3_rx_index = 0; // 当前接收的字节索引
volatile uint8_t uart3_data_ready = 0; // 数据接收完成标志
uint8_t U3_Rx_Buf[20] = {0x00};
uint8_t U3_Tx_Buf[20] = {0x00};
uint8_t battery_percentage;
uint8_t battery_temperature;
uint8_t battery_voltage;
uint8_t battery_current;


uint8_t U3_Rx_Len = 0;
uint8_t power_comm_flag = 0;

int commu_dis_count = 0;

// UART3 接收数据中断处理函数
void UART3_IRQHandler(void)
{
	commu_dis_count = 0;

    if (usart_interrupt_flag_get(UART3, USART_INT_FLAG_RBNE) != RESET) {
        U3_Rx_Buf[U3_Rx_Len++] = usart_data_receive(UART3);
        usart_interrupt_flag_clear(UART3, USART_INT_FLAG_RBNE);
    }

    if (usart_interrupt_flag_get(UART3, USART_INT_FLAG_IDLE) != RESET) {

//        for (uint8_t i = 0; i < U3_Rx_Len; i++) {
//            printf("0x%02x ", U3_Rx_Buf[i]);
//        }

        if (U3_Rx_Buf[1] == 0x01) {
            power_comm_flag = 1;
		}
        if (U3_Rx_Buf[2] == 0x01) {
            battery_percentage = U3_Rx_Buf[0];
		}
        if (U3_Rx_Buf[2] == 0x02) {
            battery_temperature = U3_Rx_Buf[0];
		}
        if (U3_Rx_Buf[2] == 0x03) {
            battery_voltage = U3_Rx_Buf[0];
		}
        if (U3_Rx_Buf[2] == 0x04) {
            battery_current = U3_Rx_Buf[0];
		}

        U3_Rx_Len = 0;
        usart_data_receive(UART3);
    }
}


// 获取接收到的数据
uint8_t uart3_receive_data(uint8_t * buffer, uint16_t length)
{
    if (uart3_data_ready) {
        for (uint16_t i = 0; i < length; i++) {
            buffer[i] = uart3_rx_buffer[i];
        }

        uart3_data_ready = 0;                       // 清除数据接收完成标志
        return 1; // 返回接收成功标志
    }

    return 0; // 数据尚未准备好
}

int start_charging_flag = 0;

void LedControllTask(void * pvParameters)
{
	int i;
	while(1) {
		if(start_charging_flag == 1) {
			for (i = 0; i < 254; i += 2) {
				set_ws2812_color(i, 255, 255);
				vTaskDelay(30);
			}
			for (i = 254; i > 0; i-=2) {
				set_ws2812_color(i, 255, 255);
				vTaskDelay(30);
			}
		}
	}
}


void CommuTask(void * pvParameters)
{
	while(1) {
		vTaskDelay(1000);
		if(commu_dis_count == 5) {
			power_comm_flag = 0;
		}
		commu_dis_count++;
	}
}


int main(void)
{
    __disable_irq();
    RCU_init();
    GPIO_init();
    CAN0_init(CAN_BAUDRATE_250K);
    //    TIMER1_init();
    UART0_init(115200);                             // ���ڴ�ӡlog
    //		UART2_init(1000000);
    UART3_init(9600);

    TIMER0_init();
    dma_tim_config();
    //	  OFF_LED;
    //DMA0_init();
    //    LOCK_pins();
    NVIC_init();
    __enable_irq();
	
    printf("System Clock Frequency: %ld Hz\r\n", rcu_clock_freq_get(CK_SYS));
    printf("AHB Clock Frequency: %ld Hz\r\n", rcu_clock_freq_get(CK_AHB));
    printf("APB1 Clock Frequency: %ld Hz\r\n", rcu_clock_freq_get(CK_APB1));
    printf("APB2 Clock Frequency: %ld Hz\r\n", rcu_clock_freq_get(CK_APB2));
    //rgb
    set_ws2812_color(0, 20, 255);
    delay_ms(500);
    set_ws2812_color(0, 20, 255);
	
    xTaskCreate(ChargingTask, "ChargingTask", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
    xTaskCreate(LedControllTask, "LEDControll", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
    xTaskCreate(CommuTask, "Commu", configMINIMAL_STACK_SIZE, NULL, 1, NULL);
	// 启动调度器
    vTaskStartScheduler();
}


void Error_Handler(void)
{
    __disable_irq();

    /* Main PWM Output Disable */
    timer_primary_output_config(TIMER0, DISABLE);

    while (1) {
    }
}


void delay_ms(const uint16_t ms)
{
    volatile uint32_t i = ms * 20000;

    while (i-- > 0) {
        __NOP();
    }
}


int fputc(int ch, FILE * f)
{
    usart_data_transmit(USART0, (uint8_t) ch);

    while (RESET == usart_flag_get(USART0, USART_FLAG_TBE))
        ;

    return ch;
}


