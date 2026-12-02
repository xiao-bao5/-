#ifndef __MENU_H__ 
#define __MENU_H__

/* 首页底部菜单的序号（Clock_Page 的返回值） */
#define MENU_MENU       1       // 菜单（图标界面）
#define MENU_SETTING    2       // 设置

void App_Init(void);            // 初始化按键、RTC，并画首页分隔符
int  Clock_Page(void);          // 首页时钟：返回选中的菜单序号
void Setting_Page(void);        // 设置界面
void IconMenu_Page(void);       // 菜单图标界面
void Stopwatch_Page(void);      // 秒表界面
void Stopwatch_Tick(void);      // 秒表时基（在 1ms 定时器中断里调用）
void Flashlight_Page(void);     // 手电筒界面

#endif
