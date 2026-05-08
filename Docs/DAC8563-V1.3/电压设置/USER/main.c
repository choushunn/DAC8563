/**********************************************************
                       康威科技
更多电子需求，请到淘宝店，康威电子竭诚为您服务 ^_^
https://kvdz.taobao.com/
**********************************************************/


#include "stm32_config.h"
#include "stdio.h"
#include "led.h"
#include "DAC8563.h"
//#include "key.h"
#include "timer.h"
//#include "task_manage.h"


int main(void)
{

	//MY_NVIC_PriorityGroup_Config(NVIC_PriorityGroup_2);	//设置中断分组
	delay_init(72);	//初始化延时函数
	LED_Init();	//初始化LED接口
	//key_init();
	//initial_lcd();
	//LCD_Clear();
	DAC8563_Init();
	delay_ms(100);
	//LCD_Refresh_Gram();
    DAC8563_WRITE(CMD_GAIN, DATA_GAIN_B2_A2);
	delay_ms(50);
    DAC_OutAB(65535,65535);
	delay_ms(100);
	while(1)
	{
        GPIO_ResetBits(GPIOC, GPIO_Pin_13); // 将PC13置低电平，LED点亮
        delay_ms(500);                      // 延时500ms
        GPIO_SetBits(GPIOC, GPIO_Pin_13);   // 将PC13置高电平，LED熄灭
        delay_ms(500);                      // 延时500ms

	}
}

