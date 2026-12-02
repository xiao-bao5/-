#include "stm32f10x.h"                  // Device header
#include "OLED.h"
#include "Key.h"
#include "Timer.h"
#include "menu.h"

/**
  * 函    数：主函数
  * 说    明：上电初始化后，在“首页时钟”和“设置”两个界面之间循环
  */
int main(void)
{
    OLED_Init();                    // OLED 初始化（清屏）
    OLED_InitBuf();                 // 清空显示缓存
    Timer_Init();                   // 定时器2：每 1ms 中断一次，用来扫描按键
    App_Init();                     // 按键、RTC 初始化，并画好首页的分隔符
    
    while (1)
    {
        /* 首页时钟：按“确认”返回选中的菜单项 */
        if (Clock_Page() == MENU_MENU)
        {
            IconMenu_Page();        // 选中“菜单”，进入图标菜单
        }
        else
        {
            Setting_Page();         // 选中“设置”，进入设置界面
        }
    }
}

/**
  * 函    数：定时器2中断服务函数
  * 说    明：每 1ms 调用一次 Stopwatch_Tick() 和 Key_Tick()，
  *          后者由它每 20ms 扫描一次按键
  */
void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
    {
        Stopwatch_Tick();
        Key_Tick();
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
    }
}
