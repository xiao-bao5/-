#include "stm32f10x.h"                  // Device header

/* 按键锁存值：中断里写入、主循环里读取，所以要加 volatile
 * 0 表示没有新按键，1/2/3 表示对应按键被按下 */
static volatile uint8_t KeyCode = 0;

/**
  * 函    数：按键初始化
  * 说    明：三个按键都配置成“上拉输入”：松开是高电平，按下是低电平
  *         按键1 -> PB1，按键2 -> PA4，按键3 -> PA6
  */
void Key_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    /* 开启 GPIOA、GPIOB 的时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB, ENABLE);
    
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;       // 上拉输入
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;           // 按键1：PB1
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_6;  // 按键2：PA4，按键3：PA6
    GPIO_Init(GPIOA, &GPIO_InitStructure);
}

/**
  * 函    数：读一次按键引脚
  * 返 回 值：1/2/3 表示对应按键按下，0 表示没有按键按下
  */
static uint8_t Key_Read(void)
{
    if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 0)      // 按键1
    {
        return 1;
    }
    if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_4) == 0)      // 按键2
    {
        return 2;
    }
    if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_6) == 0)      // 按键3
    {
        return 3;
    }
    return 0;
}

/**
  * 函    数：获取按键值
  * 返 回 值：1/2/3 表示按下的按键，0 表示没有新按键
  * 说    明：非阻塞，读一次后自动清空，不会重复返回同一个按键
  */
uint8_t Key_GetNum(void)
{
    uint8_t code = KeyCode;
    
    if (code != 0)
    {
        KeyCode = 0;            // 读走之后清空，等待下一次按下
    }
    return code;
}

/**
  * 函    数：按键扫描（在定时器中断里每 1ms 调用一次）
  * 说    明：每 20ms 检查一次，只在“松开 -> 按下”的瞬间记录按键值，
  *          这样长按也只算一次，避免菜单飞快地跳
  */
void Key_Tick(void)
{
    static uint8_t count = 0;       // 1ms 计数，累加到 20 就是 20ms
    static uint8_t lastState = 0;   // 上一次的按键状态
    uint8_t nowState;
    
    count++;
    if (count < 20)
    {
        return;
    }
    count = 0;
    
    nowState = Key_Read();
    if (lastState == 0 && nowState != 0)    // 松开 -> 按下的瞬间
    {
        KeyCode = nowState;
    }
    lastState = nowState;
}
