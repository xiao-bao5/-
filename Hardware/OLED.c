#include "stm32f10x.h"
#include "OLED_Font.h"


/*引脚配置*/
#define OLED_W_SCL(x)		GPIO_WriteBit(GPIOB, GPIO_Pin_8, (BitAction)(x))
#define OLED_W_SDA(x)		GPIO_WriteBit(GPIOB, GPIO_Pin_9, (BitAction)(x))

uint8_t OLED_DisplayBuf[8][128];

/* 静默标志：1 表示只改缓存、不发送数据（先组好一帧再统一刷新，动画不闪） */
static uint8_t OLED_Quiet = 0;

/*引脚初始化*/
void OLED_I2C_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
 	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
 	GPIO_Init(GPIOB, &GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
 	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	OLED_W_SCL(1);
	OLED_W_SDA(1);
}

/**
  * @brief  I2C开始
  * @param  无
  * @retval 无
  */
void OLED_I2C_Start(void)
{
	OLED_W_SDA(1);
	OLED_W_SCL(1);
	OLED_W_SDA(0);
	OLED_W_SCL(0);
}

/**
  * @brief  I2C停止
  * @param  无
  * @retval 无
  */
void OLED_I2C_Stop(void)
{
	OLED_W_SDA(0);
	OLED_W_SCL(1);
	OLED_W_SDA(1);
}

/**
  * @brief  I2C发送一个字节
  * @param  Byte 要发送的一个字节
  * @retval 无
  */
void OLED_I2C_SendByte(uint8_t Byte)
{
	uint8_t i;
	for (i = 0; i < 8; i++)
	{
		OLED_W_SDA(!!(Byte & (0x80 >> i)));
		OLED_W_SCL(1);
		OLED_W_SCL(0);
	}
	OLED_W_SCL(1);	//额外的一个时钟，不处理应答信号
	OLED_W_SCL(0);
}

/**
  * @brief  OLED写命令
  * @param  Command 要写入的命令
  * @retval 无
  */
void OLED_WriteCommand(uint8_t Command)
{
	if (OLED_Quiet)
	{
		return;						//静默模式下不发命令
	}
	
	OLED_I2C_Start();
	OLED_I2C_SendByte(0x78);		//从机地址
	OLED_I2C_SendByte(0x00);		//写命令
	OLED_I2C_SendByte(Command); 
	OLED_I2C_Stop();
}

/**
  * @brief  OLED写数据
  * @param  Data 要写入的数据
  * @retval 无
  */
void OLED_WriteData(uint8_t Data)
{
	if (OLED_Quiet)
	{
		return;						//静默模式下不发数据
	}
	
	OLED_I2C_Start();
	OLED_I2C_SendByte(0x78);		//从机地址
	OLED_I2C_SendByte(0x40);		//写数据
	OLED_I2C_SendByte(Data);
	OLED_I2C_Stop();
}

/**
  * @brief  设置静默模式
  * @param  Enable 1：只改缓存不发送；0：正常发送
  * @retval 无
  */
void OLED_SetQuiet(uint8_t Enable)
{
	OLED_Quiet = Enable;
}

/**
  * @brief  OLED设置光标位置
  * @param  Y 以左上角为原点，向下方向的坐标，范围：0~7
  * @param  X 以左上角为原点，向右方向的坐标，范围：0~127
  * @retval 无
  */
void OLED_SetCursor(uint8_t Y, uint8_t X)
{
	OLED_WriteCommand(0xB0 | Y);					//设置Y位置
	OLED_WriteCommand(0x10 | ((X & 0xF0) >> 4));	//设置X位置高4位
	OLED_WriteCommand(0x00 | (X & 0x0F));			//设置X位置低4位
}

/**
  * @brief  OLED清屏
  * @param  无
  * @retval 无
  */
void OLED_Clear(void)
{  
	uint8_t i, j;
	for (j = 0; j < 8; j++)
	{
		OLED_SetCursor(j, 0);
		for(i = 0; i < 128; i++)
		{
			OLED_WriteData(0x00);
		}
	}
}

/**
  * @brief  OLED显示一个字符
  * @param  Line 行位置，范围：1~4
  * @param  Column 列位置，范围：1~16
  * @param  Char 要显示的一个字符，范围：ASCII可见字符
  * @retval 无
  */
void OLED_ShowChar(uint8_t Line, uint8_t Column, char Char)
{      	
    uint8_t i;
    uint8_t Page, Col;
    
    // 显示上半部分
    Page = (Line - 1) * 2;
    Col = (Column - 1) * 8;
    OLED_SetCursor(Page, Col);
    for (i = 0; i < 8; i++)
    {
        OLED_DisplayBuf[Page][Col + i] = OLED_F8x16[Char - ' '][i];
        OLED_WriteData(OLED_F8x16[Char - ' '][i]);
    }
    
    // 显示下半部分
    Page = (Line - 1) * 2 + 1;
    OLED_SetCursor(Page, Col);
    for (i = 0; i < 8; i++)
    {
        OLED_DisplayBuf[Page][Col + i] = OLED_F8x16[Char - ' '][i + 8];
        OLED_WriteData(OLED_F8x16[Char - ' '][i + 8]);
    }
}

/**
  * @brief  OLED显示字符串
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  String 要显示的字符串，范围：ASCII可见字符
  * @retval 无
  */
void OLED_ShowString(uint8_t Line, uint8_t Column, char *String)
{
	uint8_t i;
	for (i = 0; String[i] != '\0'; i++)
	{
		OLED_ShowChar(Line, Column + i, String[i]);
	}
}

/**
  * @brief  OLED次方函数
  * @retval 返回值等于X的Y次方
  */
uint32_t OLED_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1;
	while (Y--)
	{
		Result *= X;
	}
	return Result;
}

/**
  * @brief  OLED显示数字（十进制，正数）
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字，范围：0~4294967295
  * @param  Length 要显示数字的长度，范围：1~10
  * @retval 无
  */
void OLED_ShowNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i++)							
	{
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

/**
  * @brief  OLED显示数字（十进制，带符号数）
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字，范围：-2147483648~2147483647
  * @param  Length 要显示数字的长度，范围：1~10
  * @retval 无
  */
void OLED_ShowSignedNum(uint8_t Line, uint8_t Column, int32_t Number, uint8_t Length)
{
	uint8_t i;
	uint32_t Number1;
	if (Number >= 0)
	{
		OLED_ShowChar(Line, Column, '+');
		Number1 = Number;
	}
	else
	{
		OLED_ShowChar(Line, Column, '-');
		Number1 = -Number;
	}
	for (i = 0; i < Length; i++)							
	{
		OLED_ShowChar(Line, Column + i + 1, Number1 / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

/**
  * @brief  OLED显示数字（十六进制，正数）
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字，范围：0~0xFFFFFFFF
  * @param  Length 要显示数字的长度，范围：1~8
  * @retval 无
  */
void OLED_ShowHexNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i, SingleNumber;
	for (i = 0; i < Length; i++)							
	{
		SingleNumber = Number / OLED_Pow(16, Length - i - 1) % 16;
		if (SingleNumber < 10)
		{
			OLED_ShowChar(Line, Column + i, SingleNumber + '0');
		}
		else
		{
			OLED_ShowChar(Line, Column + i, SingleNumber - 10 + 'A');
		}
	}
}

/**
  * @brief  OLED显示数字（二进制，正数）
  * @param  Line 起始行位置，范围：1~4
  * @param  Column 起始列位置，范围：1~16
  * @param  Number 要显示的数字，范围：0~1111 1111 1111 1111
  * @param  Length 要显示数字的长度，范围：1~16
  * @retval 无
  */
void OLED_ShowBinNum(uint8_t Line, uint8_t Column, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i++)							
	{
		OLED_ShowChar(Line, Column + i, Number / OLED_Pow(2, Length - i - 1) % 2 + '0');
	}
}

/**
  * @brief  画一个大号字符（高 32 像素，由 8×16 字模放大得到）
  * @param  X 左上角横坐标（像素）
  * @param  Y 左上角纵坐标（像素），必须是 8 的倍数
  * @param  Char 要显示的字符
  * @param  Wide 1：宽 8 像素；2：宽 16 像素（横向放大 2 倍）
  * @retval 无
  * @note   OLED_F8x16 是页式字模：前 8 字节是上半页的 8 列，后 8 字节是下半页，
  *         每个字节的 bit0 对应这一页最上面一行
  */
static void OLED_ShowBigCharSize(uint8_t X, uint8_t Y, char Char, uint8_t Wide)
{
	uint8_t index = (uint8_t)(Char - ' ');
	uint8_t Page, Col, r;
	uint8_t Row, SrcRow, SrcCol, Data, Bits;
	
	for (Page = 0; Page < 4; Page++)			//大字号高 32 像素，占 4 页
	{
		OLED_SetCursor(Y / 8 + Page, X);
		for (Col = 0; Col < 8 * Wide; Col++)
		{
			SrcCol = (Wide == 2) ? (Col / 2) : Col;	//横向放大时每 2 列取同一列
			Data = 0;
			for (r = 0; r < 8; r++)
			{
				Row = Page * 8 + r;					//大字号中的第 Row 行（0~31）
				SrcRow = Row / 2;					//对应 8×16 字模中的行（0~15）
				Bits = OLED_F8x16[index][(SrcRow < 8) ? SrcCol : (SrcCol + 8)];
				if (Bits & (0x01 << (SrcRow % 8)))	//字模 bit0 在上
				{
					Data |= (0x01 << r);
				}
			}
			OLED_DisplayBuf[Y / 8 + Page][X + Col] = Data;
			OLED_WriteData(Data);
		}
	}
}

/**
  * @brief  画一个大号字符（16×32，由 8×16 字模放大得到）
  * @param  X 左上角横坐标（像素）
  * @param  Y 左上角纵坐标（像素）
  * @param  Char 要显示的字符
  * @retval 无
  */
void OLED_ShowBigChar(uint8_t X, uint8_t Y, char Char)
{
	OLED_ShowBigCharSize(X, Y, Char, 2);
}

/**
  * @brief  OLED显示一个大号冒号（8×32，窄一点，看起来更像时间）
  * @param  X 左上角横坐标（像素）
  * @param  Y 左上角纵坐标（像素）
  * @retval 无
  */
void OLED_ShowBigColon(uint8_t X, uint8_t Y)
{
	OLED_ShowBigCharSize(X, Y, ':', 1);
}

/**
  * @brief  OLED显示一个大号数字（16×32）
  * @param  X 左上角横坐标（像素）
  * @param  Y 左上角纵坐标（像素）
  * @param  Number 要显示的数字
  * @param  Length 数字位数
  * @retval 无
  */
void OLED_ShowBigNum(uint8_t X, uint8_t Y, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i++)
	{
		OLED_ShowBigChar(X + i * 16, Y, Number / OLED_Pow(10, Length - i - 1) % 10 + '0');
	}
}

/**
  * @brief  OLED初始化
  * @param  无
  * @retval 无
  */
void OLED_Init(void)
{
	uint32_t i, j;
	
	for (i = 0; i < 1000; i++)			//上电延时
	{
		for (j = 0; j < 1000; j++);
	}
	
	OLED_I2C_Init();			//端口初始化
	
	OLED_WriteCommand(0xAE);	//关闭显示
	
	OLED_WriteCommand(0xD5);	//设置显示时钟分频比/振荡器频率
	OLED_WriteCommand(0x80);
	
	OLED_WriteCommand(0xA8);	//设置多路复用率
	OLED_WriteCommand(0x3F);
	
	OLED_WriteCommand(0xD3);	//设置显示偏移
	OLED_WriteCommand(0x00);
	
	OLED_WriteCommand(0x40);	//设置显示开始行
	
	OLED_WriteCommand(0xA1);	//设置左右方向，0xA1正常 0xA0左右反置
	
	OLED_WriteCommand(0xC8);	//设置上下方向，0xC8正常 0xC0上下反置

	OLED_WriteCommand(0xDA);	//设置COM引脚硬件配置
	OLED_WriteCommand(0x12);
	
	OLED_WriteCommand(0x81);	//设置对比度控制
	OLED_WriteCommand(0xCF);

	OLED_WriteCommand(0xD9);	//设置预充电周期
	OLED_WriteCommand(0xF1);

	OLED_WriteCommand(0xDB);	//设置VCOMH取消选择级别
	OLED_WriteCommand(0x30);

	OLED_WriteCommand(0xA4);	//设置整个显示打开/关闭

	OLED_WriteCommand(0xA6);	//设置正常/倒转显示

	OLED_WriteCommand(0x8D);	//设置充电泵
	OLED_WriteCommand(0x14);

	OLED_WriteCommand(0xAF);	//开启显示
		
	OLED_Clear();				//OLED清屏
}


/* 通用汉字显示（像素坐标）：X 为左上角横坐标，Y 为左上角纵坐标（8 的倍数）
 * Font 为 16×16 逐行式字模，每字 32 字节，每行 2 字节、高位在左
 * 逐行数据先转置成页数据，再写入显存
 */
static void OLED_ShowChineseAt(uint8_t X, uint8_t Y, const uint8_t (*Font)[32], uint8_t index)
{
    uint8_t i, r;
    uint8_t Upper[16] = {0};		//上半页：第 0~7 行
    uint8_t Lower[16] = {0};		//下半页：第 8~15 行
    uint8_t Page = Y / 8;

    for (r = 0; r < 16; r++)
    {
        for (i = 0; i < 16; i++)
        {
            if (Font[index][r * 2 + i / 8] & (0x80 >> (i % 8)))
            {
                if (r < 8)	Upper[i] |= (0x01 << r);
                else		Lower[i] |= (0x01 << (r - 8));	//下半页第 (r-8) 行
            }
        }
    }

    // 上半部分
    OLED_SetCursor(Page, X);
    for (i = 0; i < 16; i++)
    {
        OLED_DisplayBuf[Page][X + i] = Upper[i];  // 同步到缓存
        OLED_WriteData(Upper[i]);
    }
    
    // 下半部分
    OLED_SetCursor(Page + 1, X);
    for (i = 0; i < 16; i++)
    {
        OLED_DisplayBuf[Page + 1][X + i] = Lower[i];  // 同步到缓存
        OLED_WriteData(Lower[i]);
    }
}

/* 按“行/列”显示汉字（Column 以 16 像素为单位，从 1 开始） */
static void OLED_ShowChineseFont(uint8_t Line, uint8_t Column, const uint8_t (*Font)[32], uint8_t index)
{
    OLED_ShowChineseAt((uint8_t)((Column - 1) * 16), (uint8_t)((Line - 1) * 16), Font, index);
}

void OLED_ShowChinese(uint8_t Line, uint8_t Column, uint8_t index)
{
    OLED_ShowChineseFont(Line, Column, OLED_CF16x16, index);
}

/* 日期时间设置子页面的标签：年、月、日、时、分、秒 */
void OLED_ShowSetTimeLabel(uint8_t Line, uint8_t Column, uint8_t index)
{
    OLED_ShowChineseFont(Line, Column, Font_SetTime, index);
}

/* 菜单图标名称：按像素坐标显示，X 可以不是 16 的倍数，方便文字居中 */
void OLED_ShowMenuName(uint8_t X, uint8_t Y, uint8_t index)
{
    OLED_ShowChineseAt(X, Y, Font_MenuName, index);
}

/* 秒表页面的按钮文字：开、始、停、止、清、除 */
void OLED_ShowStopwatchLabel(uint8_t X, uint8_t Y, uint8_t index)
{
    OLED_ShowChineseAt(X, Y, Font_Stopwatch, index);
}

/**
  * @brief  OLED反向显示指定矩形区域（反白/反色）
  * @param  StartPage 起始页（0~7）
  * @param  EndPage   结束页（0~7）
  * @param  StartCol  起始列（0~127）
  * @param  EndCol    结束列（0~127）
  * @retval 无
  */
void OLED_ReverseArea(uint8_t StartPage, uint8_t EndPage, uint8_t StartCol, uint8_t EndCol)
{
    uint8_t i, j;
    
    for (i = StartPage; i <= EndPage; i++)
    {
        OLED_SetCursor(i, StartCol);		//设置光标到该页起始列
        
        for (j = StartCol; j <= EndCol; j++)
        {
            //SSD1306不支持读回显存，因此从软件缓存取原数据取反后再写入
            OLED_DisplayBuf[i][j] = (uint8_t)~OLED_DisplayBuf[i][j];
            OLED_WriteData(OLED_DisplayBuf[i][j]);
        }
    }
}

/**
  * @brief  在缓存里画一个像素（只改缓存，不发送屏幕）
  */
static void OLED_SetPixel(uint8_t X, uint8_t Y)
{
    OLED_DisplayBuf[Y / 8][X] |= (uint8_t)(0x01 << (Y % 8));
}

/**
  * @brief  把缓存中指定矩形区域刷新到屏幕
  * @param  X 左上角横坐标（像素）
  * @param  Y 左上角纵坐标（像素）
  * @param  W 宽度（像素）
  * @param  H 高度（像素）
  * @retval 无
  */
void OLED_UpdateArea(uint8_t X, uint8_t Y, uint8_t W, uint8_t H)
{
    uint8_t Page, Col;
    uint8_t PageEnd = (Y + H - 1) / 8;
    
    for (Page = Y / 8; Page <= PageEnd; Page++)
    {
        OLED_SetCursor(Page, X);
        for (Col = 0; Col < W; Col++)
        {
            OLED_WriteData(OLED_DisplayBuf[Page][X + Col]);
        }
    }
}

/**
  * @brief  OLED显示一个 32×32 图标（超出屏幕的部分自动裁掉，可传负坐标做滑动动画）
  * @param  X 左上角横坐标（像素），可正可负
  * @param  Y 左上角纵坐标（像素），必须是 8 的倍数
  * @param  Icon 图标数据：逐行式，每行 4 字节，高位在左
  * @retval 无
  */
void OLED_DrawIcon(int16_t X, uint8_t Y, const uint8_t *Icon)
{
    uint8_t Page, r, Row, Data;
    int16_t Col;
    int16_t StartX = X;
    int16_t EndX = X + 31;
    
    if (EndX < 0 || StartX > 127)           //完全在屏幕外，直接不画
    {
        return;
    }
    if (StartX < 0)  StartX = 0;            //裁掉左边超出的部分
    if (EndX > 127)  EndX = 127;            //裁掉右边超出的部分
    
    for (Page = 0; Page < 4; Page++)        //32 行，占 4 页
    {
        OLED_SetCursor(Y / 8 + Page, (uint8_t)StartX);
        for (Col = StartX; Col <= EndX; Col++)
        {
            Data = 0;
            for (r = 0; r < 8; r++)
            {
                Row = Page * 8 + r;
                if (Icon[Row * 4 + (Col - X) / 8] & (0x80 >> ((Col - X) % 8)))
                {
                    Data |= (0x01 << r);
                }
            }
            OLED_DisplayBuf[Y / 8 + Page][Col] = Data;
            OLED_WriteData(Data);
        }
    }
}

/**
  * @brief  OLED画四角框（每条边只画两端一小段，像取景框）
  * @param  X 左上角横坐标（像素）
  * @param  Y 左上角纵坐标（像素）
  * @param  W 宽度（像素）
  * @param  H 高度（像素）
  * @retval 无
  */
void OLED_DrawCornerFrame(uint8_t X, uint8_t Y, uint8_t W, uint8_t H)
{
    uint8_t i;
    uint8_t len = 8;                            //每段长度
    
    for (i = 0; i < len; i++)
    {
        OLED_SetPixel(X + i, Y);                //左上角
        OLED_SetPixel(X, Y + i);
        OLED_SetPixel(X + W - 1 - i, Y);        //右上角
        OLED_SetPixel(X + W - 1, Y + i);
        OLED_SetPixel(X + i, Y + H - 1);        //左下角
        OLED_SetPixel(X, Y + H - 1 - i);
        OLED_SetPixel(X + W - 1 - i, Y + H - 1);//右下角
        OLED_SetPixel(X + W - 1, Y + H - 1 - i);
    }
    
    OLED_UpdateArea(X, Y, W, H);
}

/**
  * @brief  OLED初始化显存缓存（在OLED_Init()之后调用一次）
  * @param  无
  * @retval 无
  */
void OLED_InitBuf(void)
{
    uint8_t i, j;
    for (i = 0; i < 8; i++)
        for (j = 0; j < 128; j++)
            OLED_DisplayBuf[i][j] = 0x00;
}

/**
  * @brief  OLED清屏（同时清缓存）
  * @param  无
  * @retval 无
  */
void OLED_ClearAll(void)
{
    uint8_t i, j;
    for (i = 0; i < 8; i++)
    {
        OLED_SetCursor(i, 0);
        for (j = 0; j < 128; j++)
        {
            OLED_DisplayBuf[i][j] = 0x00;
            OLED_WriteData(0x00);
        }
    }
}

/**
  * @brief  OLED反向单个汉字（16×16）
  * @param  Line    行号（1~4）
  * @param  Column  列号（1~8）
  * @retval 无
  */
void OLED_ReverseChinese(uint8_t Line, uint8_t Column)
{
    uint8_t StartPage = (Line - 1) * 2;
    uint8_t EndPage = StartPage + 1;
    uint8_t StartCol = (Column - 1) * 16;
    uint8_t EndCol = StartCol + 15;
    
    OLED_ReverseArea(StartPage, EndPage, StartCol, EndCol);
}

void OLED_ShowArrow_Back(uint8_t Line, uint8_t Column)
{
    uint8_t i, r;
    uint8_t Upper[16] = {0}; // 上半页：第 0~7 行
    uint8_t Lower[16] = {0}; // 下半页：第 8~15 行

    // 复用你的 OLED_ShowChinese 取模拆分逻辑
    for (r = 0; r < 16; r++)
    {
        for (i = 0; i < 16; i++)
        {
            if (OLED_Arrow_Back[r * 2 + i / 8] & (0x80 >> (i % 8)))
            {
                if (r < 8)   Upper[i] |= (0x01 << r);
                else        Lower[i] |= (0x01 << (r - 8));
            }
        }
    }

    uint8_t Page = (Line - 1) * 2;
    uint8_t Col  = (Column - 1) * 16;

    // 写上半部分 + 同步缓存
    OLED_SetCursor(Page, Col);
    for (i = 0; i < 16; i++)
    {
        OLED_DisplayBuf[Page][Col + i] = Upper[i];
        OLED_WriteData(Upper[i]);
    }
    // 写下半部分 + 同步缓存
    OLED_SetCursor(Page + 1, Col);
    for (i = 0; i < 16; i++)
    {
        OLED_DisplayBuf[Page + 1][Col + i] = Lower[i];
        OLED_WriteData(Lower[i]);
    }
}

void OLED_ShowDateTimeSetting_NoFont(uint8_t Line, uint8_t Column)
{
    uint8_t i, r, w;
    uint8_t Upper[16], Lower[16];
    uint8_t Page, Col;
    uint8_t wordIndex;
    
    // 依次显示6个字
    for (wordIndex = 0; wordIndex < 6; wordIndex++)
    {
        // 清空上下半页缓冲区
        for (i = 0; i < 16; i++)
        {
            Upper[i] = 0;
            Lower[i] = 0;
        }
        
        // 取模转换（逐行阴码转页格式）
        for (r = 0; r < 16; r++)
        {
            for (w = 0; w < 16; w++)
            {
                if (Font_DateTimeSetting[wordIndex][r * 2 + w / 8] & (0x80 >> (w % 8)))
                {
                    if (r < 8)  Upper[w] |= (0x01 << r);
                    else        Lower[w] |= (0x01 << (r - 8));
                }
            }
        }
        
        // 计算显示位置
        Page = (Line - 1) * 2;
        Col = (Column - 1 + wordIndex) * 16;
        
        // 写上半页
        OLED_SetCursor(Page, Col);
        for (i = 0; i < 16; i++)
        {
            OLED_DisplayBuf[Page][Col + i] = Upper[i];
            OLED_WriteData(Upper[i]);
        }
        
        // 写下半页
        OLED_SetCursor(Page + 1, Col);
        for (i = 0; i < 16; i++)
        {
            OLED_DisplayBuf[Page + 1][Col + i] = Lower[i];
            OLED_WriteData(Lower[i]);
        }
    }
}
