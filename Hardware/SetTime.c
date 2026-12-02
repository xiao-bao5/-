#include "stm32f10x.h"                  // Device header
#include "OLED.h"
#include "Key.h"
#include "MyRTC.h"
#include "SetTime.h"

/* 日期时间设置子页面（六个字段一屏显示，不用滚动）
 *
 * 屏幕布局（共 4 行，每行 16 像素高）：
 *   第1行：返回箭头
 *   第2行：年:2026   时:17
 *   第3行：月:10     分:34
 *   第4行：日:26     秒:55
 *   当前选中的一项会反白
 *
 * 操作方式：
 *   选择状态：按键1 上一项，按键2 下一项，按键3 开始修改
 *   修改状态：按键1 数值减1，按键2 数值加1，按键3 确认
 *   选中返回箭头时按按键3：保存到 RTC 并退出
 */

#define FIELD_COUNT     6       // 字段总数：年、月、日、时、分、秒

static uint8_t Selected;        // 0：返回箭头；1~6 对应字段 0~5
static uint8_t Editing;         // 1：正在修改数值

/**
  * 函    数：取某年某月有多少天
  */
static uint8_t DaysInMonth(uint16_t year, uint8_t month)
{
    static const uint8_t days[12] = {31,28,31,30,31,30,31,31,30,31,30,31};
    
    /* 闰年二月是 29 天 */
    if (month == 2 && ((year % 4 == 0 && year % 100 != 0) || year % 400 == 0))
    {
        return 29;
    }
    return days[month - 1];
}

/**
  * 函    数：把某个字段的值加 1 或减 1
  * 参    数：field 字段序号（0~5）；dir 为 1 加、为 -1 减
  * 说    明：每个字段都有范围，超出后从另一端绕回，例如月份 12 再加变 1
  */
static void ChangeField(uint8_t field, int8_t dir)
{
    uint8_t max;
    
    switch (field)
    {
        case 0:     // 年：2000 ~ 2099
            if (dir > 0)
            {
                MyRTC_Time[0]++;
                if (MyRTC_Time[0] > 2099) MyRTC_Time[0] = 2000;
            }
            else
            {
                if (MyRTC_Time[0] <= 2000) MyRTC_Time[0] = 2099;
                else MyRTC_Time[0]--;
            }
            break;
        
        case 1:     // 月：1 ~ 12
            if (dir > 0)
            {
                MyRTC_Time[1]++;
                if (MyRTC_Time[1] > 12) MyRTC_Time[1] = 1;
            }
            else
            {
                if (MyRTC_Time[1] <= 1) MyRTC_Time[1] = 12;
                else MyRTC_Time[1]--;
            }
            break;
        
        case 2:     // 日：1 ~ 当月最大天数
            max = DaysInMonth(MyRTC_Time[0], MyRTC_Time[1]);
            if (dir > 0)
            {
                MyRTC_Time[2]++;
                if (MyRTC_Time[2] > max) MyRTC_Time[2] = 1;
            }
            else
            {
                if (MyRTC_Time[2] <= 1) MyRTC_Time[2] = max;
                else MyRTC_Time[2]--;
            }
            break;
        
        default:    // 时、分、秒：时最大 23，分和秒最大 59
            max = (field == 3) ? 23 : 59;
            if (dir > 0)
            {
                MyRTC_Time[field]++;
                if (MyRTC_Time[field] > max) MyRTC_Time[field] = 0;
            }
            else
            {
                if (MyRTC_Time[field] == 0) MyRTC_Time[field] = max;
                else MyRTC_Time[field]--;
            }
            break;
    }
    
    /* 年或月改小以后，日可能超范围（比如 31 号改到 2 月），这里自动修正 */
    max = DaysInMonth(MyRTC_Time[0], MyRTC_Time[1]);
    if (MyRTC_Time[2] > max)
    {
        MyRTC_Time[2] = max;
    }
}

/**
  * 函    数：反白某个字段
  * 说    明：字段排成左右两列：
  *          左列（年、月、日）从第 0 列开始，右列（时、分、秒）从第 64 像素开始
  */
static void ReverseField(uint8_t field)
{
    uint8_t line = 2 + (field % 3);         // 年/时在第2行，月/分在第3行，日/秒在第4行
    uint8_t startPage = (line - 1) * 2;
    uint8_t startCol;
    uint8_t endCol;
    
    if (field < 3)                          // 左列
    {
        startCol = 0;
        endCol = (field == 0) ? 55 : 39;    // 年显示 4 位，占得更宽
    }
    else                                    // 右列
    {
        startCol = 64;
        endCol = 103;
    }
    
    OLED_ReverseArea(startPage, startPage + 1, startCol, endCol);
}

/**
  * 函    数：画整个子页面
  * 说    明：第1行箭头，下面三行分左右两列显示六个字段
  */
static void DrawPage(void)
{
    OLED_ShowArrow_Back(1, 1);              // 第1行：返回箭头
    
    /* 左列：年、月、日 */
    OLED_ShowSetTimeLabel(2, 1, 0);         // 年
    OLED_ShowChar(2, 3, ':');
    OLED_ShowNum(2, 4, MyRTC_Time[0], 4);   // 年份 4 位
    
    OLED_ShowSetTimeLabel(3, 1, 1);         // 月
    OLED_ShowChar(3, 3, ':');
    OLED_ShowNum(3, 4, MyRTC_Time[1], 2);
    
    OLED_ShowSetTimeLabel(4, 1, 2);         // 日
    OLED_ShowChar(4, 3, ':');
    OLED_ShowNum(4, 4, MyRTC_Time[2], 2);
    
    /* 右列：时、分、秒 */
    OLED_ShowSetTimeLabel(2, 5, 3);         // 时
    OLED_ShowChar(2, 11, ':');
    OLED_ShowNum(2, 12, MyRTC_Time[3], 2);
    
    OLED_ShowSetTimeLabel(3, 5, 4);         // 分
    OLED_ShowChar(3, 11, ':');
    OLED_ShowNum(3, 12, MyRTC_Time[4], 2);
    
    OLED_ShowSetTimeLabel(4, 5, 5);         // 秒
    OLED_ShowChar(4, 11, ':');
    OLED_ShowNum(4, 12, MyRTC_Time[5], 2);
    
    /* 反白当前选中项 */
    if (Selected == 0)
    {
        OLED_ReverseChinese(1, 1);
    }
    else
    {
        ReverseField(Selected - 1);
    }
}

/**
  * 函    数：日期时间设置子页面主循环
  * 说    明：修改只在内存里进行，选中箭头确认后才写入 RTC
  */
void DateTime_Page(void)
{
    uint8_t key;
    
    MyRTC_ReadTime();       // 先读一次当前时间
    
    Selected = 1;           // 默认选中“年”
    Editing = 0;
    
    OLED_ClearAll();
    DrawPage();
    
    while (1)
    {
        key = Key_GetNum();
        if (key == 0)       // 没有新按键
        {
            continue;
        }
        
        if (key == 1)
        {
            if (Editing)                    // 修改中：数值减1
            {
                ChangeField(Selected - 1, -1);
            }
            else                            // 选择中：上一项
            {
                Selected = (Selected == 0) ? FIELD_COUNT : Selected - 1;
            }
        }
        else if (key == 2)
        {
            if (Editing)                    // 修改中：数值加1
            {
                ChangeField(Selected - 1, 1);
            }
            else                            // 选择中：下一项
            {
                Selected = (Selected >= FIELD_COUNT) ? 0 : Selected + 1;
            }
        }
        else                                // key == 3
        {
            if (Editing)                    // 修改中：确认本项
            {
                Editing = 0;
            }
            else if (Selected == 0)         // 选中箭头：保存并退出
            {
                MyRTC_SetTime();
                return;
            }
            else                            // 选择中：开始修改
            {
                Editing = 1;
            }
        }
        
        DrawPage();
    }
}
