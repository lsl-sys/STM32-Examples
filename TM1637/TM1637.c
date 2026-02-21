#include <TM1637.h>
//买的Tm1637模块 对应的段码表
const uint8_t tm1637_NumTab[] = 
{
	//0,	1,	 2,	  3,	 4,	  5,	 6,   7,   8,   9,   A,   b,  C,    d,   E,   F,  	
	0x3F,0x06,0x5B,0x4F,0x66,0x6D,0x7D,0x07,0x7F,0x6F,0x77,0x7C,0x39,0x5E,0x79,0x71,
};

//底层硬件函数 移植代码时修改
void tm1637_delay_us(uint8_t us)
{   
    /*
    uint16_t differ = 0xffff-us-5;				
	__HAL_TIM_SET_COUNTER(&htim4,differ);	//设定TIM1计数器起始值
	HAL_TIM_Base_Start(&htim4);		//启动定时器	
	
	while(differ < 0xffff-5){	//判断
		differ = __HAL_TIM_GET_COUNTER(&htim4);		//查询计数器的计数值
	}
	HAL_TIM_Base_Stop(&htim4);
    */  //微秒延时
	us *= 100;
    while(us--);
}

void tm1637_w_clk(TM1637* self,uint8_t state)
{
    HAL_GPIO_WritePin(self->clk_port,self->clk_pin,state==0?GPIO_PIN_RESET:GPIO_PIN_SET); 
    tm1637_delay_us(2);
}

void tm1637_w_dio(TM1637* self,uint8_t state)
{
    HAL_GPIO_WritePin(self->dio_port,self->dio_pin,state==0?GPIO_PIN_RESET:GPIO_PIN_SET); 
    tm1637_delay_us(2);
}

uint8_t tm1637_r_dio(TM1637* self)
{
    uint8_t temp = HAL_GPIO_ReadPin(self->dio_port,self->dio_pin);
    tm1637_delay_us(2);
    return temp;
}

//引脚模式函数
void tm1637_dio_pin_INmode(TM1637* self)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = self->dio_pin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(self->dio_port, &GPIO_InitStruct);
}

void tm1637_dio_pin_OUTmode(TM1637* self)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = self->dio_pin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(self->dio_port, &GPIO_InitStruct);
}

//通信函数
void tm1637_start(TM1637* self)
{
    tm1637_w_clk(self,1);
    tm1637_w_dio(self,1);
    tm1637_w_dio(self,0);
    tm1637_w_clk(self,0);
}

void tm1637_stop(TM1637* self)
{
    tm1637_w_clk(self,0);
    tm1637_w_dio(self,0);
    tm1637_w_clk(self,1); 
    tm1637_w_dio(self,1);
}

uint8_t tm1637_ack(TM1637* self)
{
    uint8_t ack = 0;
    tm1637_w_clk(self,0);
    ack = tm1637_r_dio(self);
    tm1637_w_clk(self,1);
    tm1637_w_clk(self,0);
    return ack; 
}

void tm1637_send_byte(TM1637* self,uint8_t data)
{
    uint8_t i = 0;
    for(i=0;i<8;i++) 
    {
        tm1637_w_clk(self,0);
        tm1637_w_dio(self,data&0x01);
        tm1637_w_clk(self,1); 
        data>>=1;
    }
}

//功能函数
void tm1637_init(struct TM1637* self,GPIO_TypeDef* clk_port,uint16_t clk_pin,GPIO_TypeDef* dio_port,uint16_t dio_pin)
{
    self->clk_pin = clk_pin;
    self->dio_pin = dio_pin;
    self->clk_port = clk_port;
    self->dio_port = dio_port;

    tm1637_w_clk(self,1);
    tm1637_w_dio(self,1);
}

uint8_t tm1637_Sacnkey(TM1637* self)
{
    uint8_t data = 0;
    uint8_t i = 0;
    tm1637_start(self);
    tm1637_send_byte(self,0x42);
    tm1637_ack(self);
    tm1637_dio_pin_INmode(self);
    for(i=0;i<8;i++) 
    {
        tm1637_w_clk(self,0);
        data = data>>1;
        tm1637_delay_us(30);
        tm1637_w_clk(self,1);
        if(tm1637_r_dio(self)) data|=0x80;
    }
    tm1637_dio_pin_OUTmode(self);
    tm1637_ack(self);
    tm1637_stop(self);
    return data;
}

void tm1637_display(struct TM1637* self,uint32_t num,uint8_t light,uint8_t point)
{
    if(num>9999) num = 9999;
    if(light>7) light = 7;
    if(point>1) point = 1;
    uint8_t data_tmpe[4] = {0};
    data_tmpe[0] = num/1000;
    data_tmpe[1] = num%1000/100;
    data_tmpe[2] = num%1000%100/10;
    data_tmpe[3] = num%1000%100%10;

    tm1637_start(self); 
    tm1637_send_byte(self,0x40);
    tm1637_ack(self);
    tm1637_stop(self);

    tm1637_start(self);
    tm1637_send_byte(self,0xc0);
    tm1637_ack(self);
    for(uint8_t i=0;i<4;i++)
    {
        if(i == 1)
        {
            tm1637_send_byte(self,tm1637_NumTab[data_tmpe[i]] | point<<7);
            tm1637_ack(self); 
        }
        else
        {
            tm1637_send_byte(self,tm1637_NumTab[data_tmpe[i]]);
            tm1637_ack(self); 
        }
    }
    tm1637_stop(self);
    tm1637_start(self);
    tm1637_send_byte(self,0x88+light);
    tm1637_ack(self);
    tm1637_stop(self);

}
