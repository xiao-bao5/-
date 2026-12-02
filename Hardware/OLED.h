#ifndef __OLED_H
#define __OLED_H

void OLED_Init(void);
void OLED_Clear(void);
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char);
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String);
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length);
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);
void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length);

void OLED_ShowBigColon(uint8_t X, uint8_t Y);
void OLED_ShowBigNum(uint8_t X, uint8_t Y, uint32_t Number, uint8_t Length);
void OLED_ShowBigChar(uint8_t X, uint8_t Y, char Char);

void OLED_ShowChinese(uint8_t Line, uint8_t Column, uint8_t index);
void OLED_ShowSetTimeLabel(uint8_t Line, uint8_t Column, uint8_t index);
void OLED_ShowMenuName(uint8_t X, uint8_t Y, uint8_t index);
void OLED_ShowStopwatchLabel(uint8_t X, uint8_t Y, uint8_t index);

void OLED_InitBuf(void);
void OLED_ClearAll(void);
void OLED_ReverseArea(uint8_t StartPage, uint8_t EndPage, uint8_t StartCol, uint8_t EndCol);
void OLED_ReverseChinese(uint8_t Line, uint8_t Column);
void OLED_ShowArrow_Back(uint8_t Line, uint8_t Column);
void OLED_ShowDateTimeSetting_NoFont(uint8_t Line, uint8_t Column);

void OLED_DrawIcon(int16_t X, uint8_t Y, const uint8_t *Icon);
void OLED_DrawCornerFrame(uint8_t X, uint8_t Y, uint8_t W, uint8_t H);
void OLED_UpdateArea(uint8_t X, uint8_t Y, uint8_t W, uint8_t H);
void OLED_SetQuiet(uint8_t Enable);

#endif
