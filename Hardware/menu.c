#include "stm32f10x.h"                  // Device header
#include "MyRTC.h"
#include "OLED.h"
#include "Key.h"
#include "SetTime.h"
#include "MenuIcon.h"
#include "Delay.h"
#include "menu.h"

/**************************************************** 首页时钟 ****************************************************/

static uint8_t ClockIndex = MENU_MENU;      // 首页当前选中的菜单项

/**
  * 函    数：初始化按键和 RTC，并画好首页的固定符号
  */
void App_Init(void)
{
    Key_Init();
    MyRTC_Init();
    
    OLED_ShowString(1, 1, "  -  -");        // 日期里的两个“-”
}

/**
  * 函    数：显示日期（年取后两位）
  */
static void Show_Date(void)
{
    OLED_ShowNum(1, 1, MyRTC_Time[0] % 100, 2);     // 年：26
    OLED_ShowNum(1, 4, MyRTC_Time[1], 2);           // 月：10
    OLED_ShowNum(1, 7, MyRTC_Time[2], 2);           // 日：26
}

/**
  * 函    数：显示时间（16×32 大字号，占第 2、3 行）
  * 说    明：6 个数字各 16 像素 + 2 个冒号各 8 像素 = 112 像素，
  *          从 x=8 开始，左右各留 8 像素，水平居中
  */
static void Show_Time(void)
{
    OLED_ShowBigNum(8, 16, MyRTC_Time[3], 2);       // 时：8~39
    OLED_ShowBigColon(40, 16);                      // 冒号：40~47
    OLED_ShowBigNum(48, 16, MyRTC_Time[4], 2);      // 分：48~79
    OLED_ShowBigColon(80, 16);                      // 冒号：80~87
    OLED_ShowBigNum(88, 16, MyRTC_Time[5], 2);      // 秒：88~119
}

/**
  * 函    数：显示底部菜单，并反白当前选中项
  */
static void Show_Menu(void)
{
    OLED_ShowChinese(4, 1, 0);      // 菜
    OLED_ShowChinese(4, 2, 1);      // 单
    OLED_ShowChinese(4, 7, 2);      // 设
    OLED_ShowChinese(4, 8, 3);      // 置
    
    if (ClockIndex == MENU_MENU)
    {
        OLED_ReverseChinese(4, 1);
        OLED_ReverseChinese(4, 2);
    }
    else
    {
        OLED_ReverseChinese(4, 7);
        OLED_ReverseChinese(4, 8);
    }
}

/**
  * 函    数：首页时钟主循环
  * 返 回 值：按“确认”时选中的菜单序号（MENU_MENU 或 MENU_SETTING）
  * 说    明：按键1/2 切换菜单，按键3 确认；
  *          只有日期、时间或选中项发生变化时才重画，避免整屏闪烁
  */
int Clock_Page(void)
{
    uint8_t lastDay = 0;            // 上一次显示的日
    uint8_t lastSecond = 0xFF;      // 上一次显示的秒
    uint8_t lastIndex = 0;          // 上一次显示的选中项
    uint8_t key;
    
    /* 清掉上一个界面留下的内容，再画日期的分隔符 */
    OLED_ClearAll();
    OLED_ShowString(1, 1, "  -  -");
    
    while (1)
    {
        key = Key_GetNum();
        
        if (key == 1 || key == 2)           // 上一项 / 下一项（只有两项，效果一样）
        {
            ClockIndex = (ClockIndex == MENU_MENU) ? MENU_SETTING : MENU_MENU;
        }
        else if (key == 3)                  // 确认：返回选中的菜单
        {
            OLED_ClearAll();
            return ClockIndex;
        }
        
        MyRTC_ReadTime();                   // 读取最新时间
        
        if ((uint8_t)MyRTC_Time[2] != lastDay)      // 日变了
        {
            lastDay = (uint8_t)MyRTC_Time[2];
            Show_Date();
        }
        if ((uint8_t)MyRTC_Time[5] != lastSecond)   // 秒变了
        {
            lastSecond = (uint8_t)MyRTC_Time[5];
            Show_Time();
        }
        if (ClockIndex != lastIndex)                // 选中项变了
        {
            lastIndex = ClockIndex;
            Show_Menu();
        }
    }
}

/**************************************************** 设置界面 ****************************************************/

/**
  * 函    数：画设置界面的两项：返回箭头 + “时间日期设置”
  */
static void Show_Setting_Items(void)
{
    OLED_ShowArrow_Back(1, 1);                  // 第1行：返回箭头
    OLED_ShowDateTimeSetting_NoFont(2, 2);      // 第2行：时间日期设置（6个汉字）
}

/**
  * 函    数：设置界面主循环
  * 说    明：按键1/2 切换“返回”和“时间日期设置”，按键3 确认；
  *          选中“返回”确认后回到首页，选中“时间日期设置”确认后进入子页面
  */
void Setting_Page(void)
{
    uint8_t index = 1;          // 1：返回箭头；2：时间日期设置
    uint8_t lastIndex = 0;      // 上一次显示的选中项
    uint8_t key;
    uint8_t i;
    
    OLED_ClearAll();
    Show_Setting_Items();
    
    while (1)
    {
        key = Key_GetNum();
        
        if (key == 1 || key == 2)           // 上一项 / 下一项
        {
            index = (index == 1) ? 2 : 1;
        }
        else if (key == 3)                  // 确认
        {
            if (index == 1)                 // 选中“返回”：回首页
            {
                OLED_ClearAll();
                return;
            }
            
            DateTime_Page();                // 选中“时间日期设置”：进入子页面
            OLED_ClearAll();                // 子页面退出后，重画设置界面
            lastIndex = 0;                  // 强制刷新一次
        }
        
        if (index != lastIndex)             // 选中项变了才重画
        {
            lastIndex = index;
            Show_Setting_Items();
            
            if (index == 1)
            {
                OLED_ReverseChinese(1, 1);              // 反白返回箭头
            }
            else
            {
                for (i = 2; i <= 7; i++)                // 反白“时间日期设置”6个字
                {
                    OLED_ReverseChinese(2, i);
                }
            }
        }
    }
}

/**************************************************** 秒表 ****************************************************/

#define STOPWATCH_IDLE      0           // 未开始：数值为 00:00:00，按键1 开始
#define STOPWATCH_RUN       1           // 正在计时：按键1 停止
#define STOPWATCH_STOP      2           // 已停止：按键1 继续，按键2 清除
#define STOPWATCH_MAX_MS    5999990UL   // 最大显示 99:59:99

/* 底部三个按钮的横坐标：开始、停止、清除，每个按钮占 32 像素 */
static const uint8_t StopwatchButtonX[3] = {8, 48, 88};

static volatile uint32_t StopwatchMs = 0;   // 计时值，单位 1ms
static volatile uint8_t StopwatchRun = 0;   // 1：正在计时

/**
  * 函    数：秒表时基（在定时器 2 的 1ms 中断里调用）
  * 说    明：只有正在计时时才累加，加到 99:59:99 后不再增加
  */
void Stopwatch_Tick(void)
{
    if (StopwatchRun && StopwatchMs < STOPWATCH_MAX_MS)
    {
        StopwatchMs++;
    }
}

/**
  * 函    数：把 1ms 计时值换算成 分、秒、百分秒
  */
static void Stopwatch_GetTime(uint32_t *mm, uint32_t *ss, uint32_t *cs)
{
    uint32_t ms = StopwatchMs;              //只读一次，避免中途被中断改掉
    
    *mm = ms / 60000;
    *ss = (ms / 1000) % 60;
    *cs = (ms / 10) % 100;
}

/**
  * 函    数：画中间的大字号时间 00:00:00（分:秒:百分秒）
  */
static void Show_Stopwatch_Time(void)
{
    uint32_t mm, ss, cs;
    
    Stopwatch_GetTime(&mm, &ss, &cs);
    
    OLED_ShowBigNum(8, 16, mm, 2);          // 分：8~39
    OLED_ShowBigColon(40, 16);              // 冒号：40~47
    OLED_ShowBigNum(48, 16, ss, 2);         // 秒：48~79
    OLED_ShowBigColon(80, 16);              // 冒号：80~87
    OLED_ShowBigNum(88, 16, cs, 2);         // 百分秒：88~119
}

/**
  * 函    数：画底部的三个按钮文字：开始、停止、清除
  */
static void Show_Stopwatch_Buttons(void)
{
    OLED_ShowStopwatchLabel(8, 48, 0);      // 开
    OLED_ShowStopwatchLabel(24, 48, 1);     // 始
    OLED_ShowStopwatchLabel(48, 48, 2);     // 停
    OLED_ShowStopwatchLabel(64, 48, 3);     // 止
    OLED_ShowStopwatchLabel(88, 48, 4);     // 清
    OLED_ShowStopwatchLabel(104, 48, 5);    // 除
}

/**
  * 函    数：反白当前状态对应的按钮
  * 参    数：lastState 上一个状态（0xFF 表示刚进页面，没有旧按钮要复原）
  *          state 新状态，数值正好等于按钮序号
  */
static void Reverse_Stopwatch_Button(uint8_t lastState, uint8_t state)
{
    if (lastState < 3)                      //先把上一个按钮的白色底恢复
    {
        OLED_ReverseArea(6, 7, StopwatchButtonX[lastState], StopwatchButtonX[lastState] + 31);
    }
    OLED_ReverseArea(6, 7, StopwatchButtonX[state], StopwatchButtonX[state] + 31);
}

/**
  * 函    数：秒表界面主循环
  * 说    明：按键1 开始 / 停止（停止后再按可继续）；按键2 在停止状态下清除；
  *          按键3 退出；反白的按钮表示当前所处的状态
  */
void Stopwatch_Page(void)
{
    uint8_t key;
    uint8_t state = STOPWATCH_IDLE;
    uint8_t lastState = 0xFF;
    uint32_t lastMm = 0, lastSs = 0, lastCs = 0;
    uint32_t mm, ss, cs;
    
    StopwatchRun = 0;                       //每次进入都从零开始
    StopwatchMs = 0;
    
    OLED_ClearAll();
    OLED_ShowArrow_Back(1, 1);              //第1行：返回箭头
    OLED_ShowMenuName(48, 0, 2);            //标题：秒
    OLED_ShowMenuName(64, 0, 3);            //标题：表
    Show_Stopwatch_Time();
    Show_Stopwatch_Buttons();
    Reverse_Stopwatch_Button(lastState, state);
    lastState = state;
    
    while (1)
    {
        key = Key_GetNum();
        
        if (key == 3)                       //退出秒表
        {
            StopwatchRun = 0;
            StopwatchMs = 0;
            OLED_ClearAll();
            return;
        }
        else if (key == 1)                  //开始 / 停止 / 继续
        {
            if (state == STOPWATCH_RUN)
            {
                state = STOPWATCH_STOP;
                StopwatchRun = 0;
            }
            else
            {
                state = STOPWATCH_RUN;
                StopwatchRun = 1;
            }
        }
        else if (key == 2)                  //已停止时清除，回到 00:00:00
        {
            if (state == STOPWATCH_STOP)
            {
                state = STOPWATCH_IDLE;
                StopwatchMs = 0;
            }
        }
        
        if (state != lastState)             //状态变了才改反白
        {
            Reverse_Stopwatch_Button(lastState, state);
            lastState = state;
        }
        
        /* 只重画变化的那一组数字，避免每 10ms 整屏重画 */
        Stopwatch_GetTime(&mm, &ss, &cs);
        if (mm != lastMm)
        {
            OLED_ShowBigNum(8, 16, mm, 2);
            lastMm = mm;
        }
        if (ss != lastSs)
        {
            OLED_ShowBigNum(48, 16, ss, 2);
            lastSs = ss;
        }
        if (cs != lastCs)
        {
            OLED_ShowBigNum(88, 16, cs, 2);
            lastCs = cs;
        }
    }
}

/**************************************************** 手电筒 ****************************************************/

#define FLASHLIGHT_OFF      0           // 选项：OFF，LED 熄灭
#define FLASHLIGHT_ON       1           // 选项：ON，LED 点亮

/**
  * 函    数：手电筒 LED 初始化（PB15 推挽输出，默认熄灭）
  * 说    明：LED 低电平点亮（与工程里的 LED 模块一致），所以输出高电平为熄灭
  */
static void Flashlight_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    
    GPIO_SetBits(GPIOB, GPIO_Pin_15);       //上电默认熄灭
}

static void Flashlight_ON(void)
{
    GPIO_ResetBits(GPIOB, GPIO_Pin_15);     //低电平点亮
}

static void Flashlight_OFF(void)
{
    GPIO_SetBits(GPIOB, GPIO_Pin_15);       //高电平熄灭
}

/* 两个选项都用 16×32 大字号显示：OFF 在左、ON 在右，各自反白的范围 */
#define FLASHLIGHT_CURSOR_OFF   0       // 光标停在OFF上
#define FLASHLIGHT_CURSOR_ON    1       // 光标停在ON上
#define FLASHLIGHT_CURSOR_BACK  2       // 光标停在返回箭头上

static const uint8_t FlashlightOptionX[2] = {16, 80};
static const uint8_t FlashlightOptionW[2] = {48, 32};

/**
  * 函    数：放大画OFF和ON两个选项（同一行，左边OFF、右边ON）
  */
static void Show_Flashlight_Options(void)
{
    OLED_ShowBigChar(16, 16, 'O');
    OLED_ShowBigChar(32, 16, 'F');
    OLED_ShowBigChar(48, 16, 'F');
    
    OLED_ShowBigChar(80, 16, 'O');
    OLED_ShowBigChar(96, 16, 'N');
}

/**
  * 函    数：反白光标所在的位置
  * 参    数：lastCursor 上一次的光标位置（0xFF 表示刚进页面，没有旧位置要复原）
  *          cursor 新光标位置：0 OFF、1 ON、2 返回箭头
  */
static void Reverse_Flashlight_Cursor(uint8_t lastCursor, uint8_t cursor)
{
    if (lastCursor == FLASHLIGHT_CURSOR_BACK)
    {
        OLED_ReverseChinese(1, 1);              //恢复返回箭头
    }
    else if (lastCursor < 2)
    {
        OLED_ReverseArea(2, 5, FlashlightOptionX[lastCursor],
                         FlashlightOptionX[lastCursor] + FlashlightOptionW[lastCursor] - 1);
    }
    
    if (cursor == FLASHLIGHT_CURSOR_BACK)
    {
        OLED_ReverseChinese(1, 1);              //反白返回箭头
    }
    else
    {
        OLED_ReverseArea(2, 5, FlashlightOptionX[cursor],
                         FlashlightOptionX[cursor] + FlashlightOptionW[cursor] - 1);
    }
}

/**
  * 函    数：手电筒界面主循环
  * 说    明：刚进页面时 LED 熄灭，光标停在返回箭头上；
  *          按键2 点亮/熄灭 LED，光标随之移到 ON / OFF 上；
  *          按键3 退出（退出时自动关灯）
  */
void Flashlight_Page(void)
{
    uint8_t key;
    uint8_t led = FLASHLIGHT_OFF;
    uint8_t cursor = FLASHLIGHT_CURSOR_BACK;
    uint8_t lastCursor = 0xFF;
    
    Flashlight_Init();
    
    OLED_ClearAll();
    OLED_ShowArrow_Back(1, 1);              //第1行：返回箭头
    OLED_ShowMenuName(40, 0, 4);            //标题：手
    OLED_ShowMenuName(56, 0, 5);            //标题：电
    OLED_ShowMenuName(72, 0, 6);            //标题：筒
    Show_Flashlight_Options();
    Reverse_Flashlight_Cursor(lastCursor, cursor);
    lastCursor = cursor;
    
    while (1)
    {
        key = Key_GetNum();
        
        if (key == 3)                       //退出，顺便关灯
        {
            Flashlight_OFF();
            OLED_ClearAll();
            return;
        }
        else if (key == 2)                  //OFF / ON 切换
        {
            led = (led == FLASHLIGHT_OFF) ? FLASHLIGHT_ON : FLASHLIGHT_OFF;
            
            if (led == FLASHLIGHT_ON)
            {
                Flashlight_ON();
                cursor = FLASHLIGHT_CURSOR_ON;
            }
            else
            {
                Flashlight_OFF();
                cursor = FLASHLIGHT_CURSOR_OFF;
            }
        }
        
        if (cursor != lastCursor)           //光标移动了才改反白
        {
            Reverse_Flashlight_Cursor(lastCursor, cursor);
            lastCursor = cursor;
        }
    }
}

/**************************************************** 菜单图标界面 ****************************************************/

#define ICON_COUNT      7       // 图标总数
#define ICON_Y          8       // 图标顶端纵坐标（8~39，占第2、3行）
#define ICON_LEFT_X     8       // 左边图标的横坐标
#define ICON_MID_X      48      // 中间图标的横坐标
#define ICON_RIGHT_X    88      // 右边图标的横坐标
#define FRAME_X         44      // 选中框左上角坐标
#define FRAME_Y         4
#define FRAME_SIZE      40      // 选中框边长
#define NAME_Y          48      // 名称的纵坐标（第4行）
#define ICON_STEP       4       // 滑动时每帧移动的像素数
#define ICON_FRAME_MS   6       // 每帧停留时间（毫秒）

/**
  * 函    数：在图标下方（第4行）居中显示图标名称
  * 参    数：iconIndex 图标序号//  /ˈaɪkɒn/ 图标   /ˈɪndeks/索引；（物价和工资等）指数；指标,序号

  */
static void Draw_Menu_Name(uint8_t iconIndex)
{
    const uint8_t *name = Menu_NameIndex[iconIndex];
    uint8_t len = 0;
    uint8_t i;
    uint8_t x;
    
    while (len < 3 && name[len] != 0xFF)        //统计名称有几个字
    {
        len++;
    }
    
    x = (uint8_t)(64 - len * 8);                //每个汉字 16 像素，整体水平居中
    for (i = 0; i < len; i++)
    {
        OLED_ShowMenuName(x + i * 16, NAME_Y, name[i]);
    }
}

/**
  * 函    数：画一屏图标菜单（最多三个图标 + 中间的四角框 + 名称）
  * 参    数：selected 当前选中的图标序号（0~6）
  * 说    明：最右边/最左边没有图标时就不画，所以第一个只有“中+右”，
  *          最后一个只有“左+中”
  */
static void Draw_Icon_Menu(uint8_t selected)
{
    OLED_ClearAll();
    
    if (selected > 0)                   //左边还有图标才画
    {
        OLED_DrawIcon(ICON_LEFT_X, ICON_Y, Menu_Icons[selected - 1]);
    }
    
    OLED_DrawIcon(ICON_MID_X, ICON_Y, Menu_Icons[selected]);
    
    if (selected < ICON_COUNT - 1)      //右边还有图标才画
    {
        OLED_DrawIcon(ICON_RIGHT_X, ICON_Y, Menu_Icons[selected + 1]);
    }
    
    /* 给中间的图标套一个四角框，表示当前选中 */
    OLED_DrawCornerFrame(FRAME_X, FRAME_Y, FRAME_SIZE, FRAME_SIZE);
    
    Draw_Menu_Name(selected);           //第4行显示名称
}

/**
  * 函    数：画滑动过程中的一帧
  * 参    数：shift 整组图标的横向偏移（负值向左、正值向右）
  *          center 当前屏幕中心的图标序号
  *          nameIndex 底部要显示的名称（目标图标的名称）
  * 说    明：先在“静默模式”下把这一帧画进缓存，最后一次性刷新到屏幕，
  *          这样中间过程不会出现清屏闪烁
  */
static void Draw_Icon_Frame(int16_t shift, uint8_t center, uint8_t nameIndex)   //  /freɪm/ n. 框架，边框；
{
    int16_t x;
    uint8_t i;
    
    OLED_SetQuiet(1);                       //只改缓存，不发屏幕
    OLED_ClearAll();
    
    for (i = 0; i < ICON_COUNT; i++)
    {
        /* 离中心图标每远一个，就相差 40 像素（32 宽 + 8 间隔） */
        x = 48 + ((int16_t)i - (int16_t)center) * 40 + shift;
        if (x > -32 && x < 128)             //只画能看见的图标
        {
            OLED_DrawIcon(x, ICON_Y, Menu_Icons[i]);
        }
    }
    
    OLED_DrawCornerFrame(FRAME_X, FRAME_Y, FRAME_SIZE, FRAME_SIZE);
    Draw_Menu_Name(nameIndex);
    OLED_SetQuiet(0);
    
    OLED_UpdateArea(0, 0, 128, 64);         //把这一帧一次性刷新
}

/**
  * 函    数：图标平滑滑动，从 from 移动到 to（两者相差 1）
  * 说    明：整组图标每次移动 4 像素，移动 40 像素正好一格，共 10 帧
  */
static void Slide_Icon_Menu(uint8_t from, uint8_t to)       //  /slaɪd/滑行，滑动；滑落
{
    int16_t shift;
    int8_t dir;
    uint8_t step;
    
    dir = (to > from) ? -1 : 1;             //下一个：整组左移；上一个：整组右移
    
    for (step = ICON_STEP; step <= 40; step += ICON_STEP)
    {
        shift = dir * (int16_t)step;
        Draw_Icon_Frame(shift, from, to);
        Delay_ms(ICON_FRAME_MS);
    }
}

/**
  * 函    数：图标对应的功能界面（目前是占位，功能先不写）
  * 参    数：index 图标序号
  * 说    明：现在只把图标画在屏幕中间，按按键3返回菜单；
  *          以后各个图标的具体功能就写在这个函数里
  */
static void Icon_Function_Page(uint8_t index)
{
    uint8_t key;
    
    if (index == 1)                             //1 号图标：秒表
    {
        Stopwatch_Page();
        return;
    }
    if (index == 2)                             //2 号图标：手电筒
    {
        Flashlight_Page();
        return;
    }
    
    OLED_ClearAll();
    OLED_ShowArrow_Back(1, 1);                  //左上角画返回箭头
    OLED_DrawIcon(ICON_MID_X, ICON_Y, Menu_Icons[index]);
    Draw_Menu_Name(index);                      //底部显示名称
    
    do
    {
        key = Key_GetNum();
    } while (key != 3);                         //按按键3返回菜单
}

/**
  * 函    数：菜单图标界面主循环
  * 说    明：按键1 图形向左移动一位，按键2 图形向右移动一位，
  *          按键3 进入中间图标对应的界面；
  *          不循环：选到第一个/最后一个后再往边界方向按，图标不动；
  *          中间的“退出”图标（序号0）按按键3 直接回首页
  */
void IconMenu_Page(void)
{
    uint8_t selected = 0;       //第一次进入选中“退出”图标（显示在中间）
    uint8_t key;
    
    Draw_Icon_Menu(selected);
    
    while (1)
    {
        key = Key_GetNum();
        
        if (key == 1)           //图形向左移动一位：选中右边的图标
        {
            if (selected < ICON_COUNT - 1)      //已经是最后一个就不动
            {
                Slide_Icon_Menu(selected, selected + 1);
                selected++;
            }
        }
        else if (key == 2)      //图形向右移动一位：选中左边的图标
        {
            if (selected > 0)                   //已经是第一个就不动
            {
                Slide_Icon_Menu(selected, selected - 1);
                selected--;
            }
        }
        else if (key == 3)      //进入中间图标对应的界面
        {
            if (selected == 0)  //“退出”图标：回到首页时钟
            {
                OLED_ClearAll();
                return;
            }
            
            Icon_Function_Page(selected);
            Draw_Icon_Menu(selected);   //从功能页回来后重画菜单
        }
    }
}
