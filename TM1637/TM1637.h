/**
 * @brief 写于2025/7/28 用c语言编写 用于esp32 方便移植到stm32
 * @author lsl-sys
 */
#ifdef __cplusplus
extern "C" {
#endif
#include <main.h>
#include <tim.h>

typedef struct TM1637
{
    //引脚定义
    uint8_t clk_pin;
    uint8_t dio_pin;

    GPIO_TypeDef* clk_port;
    GPIO_TypeDef* dio_port;

    //初始化
    void (*init)(struct TM1637* self,GPIO_TypeDef* clk_port,uint16_t clk_pin,GPIO_TypeDef* dio_port,uint16_t dio_pin);
    //显示函数
    void (*display)(struct TM1637* self,uint32_t num,uint8_t light,uint8_t point);
    //按键扫描
    uint8_t (*Sacnkey)(struct TM1637* self);
}TM1637;

//初始化函数
/**
 * @param clk_pin 时钟引脚
 * @param dio_pin 数据引脚
 */
void tm1637_init(struct TM1637* self,GPIO_TypeDef* clk_port,uint16_t clk_pin,GPIO_TypeDef* dio_port,uint16_t dio_pin);

/**
 * @param light 亮度       范围在0-7之间 0为最低亮度 7为最高亮度
 * @param num   显示的数字  范围在0-9999之间
 * @param point 显示的小数点 范围在0-1之间 0为不显示小数点 1为显示小数点
 */
void tm1637_display(struct TM1637* self,uint32_t num,uint8_t light,uint8_t point);

//按键扫描
uint8_t tm1637_Sacnkey(struct TM1637* self);
//定义实例初始化器
#define TM1637_Init { .init = tm1637_init , .display = tm1637_display ,.Sacnkey = tm1637_Sacnkey} 

/*
示例
TM1637 tm1637 = TM1637_Init;
void main(){
    tm1637.init(&tm1637,5,4);
    tm1637.display(&tm1637,4567,7,1); 
}
*/
#ifdef __cplusplus
}
#endif
