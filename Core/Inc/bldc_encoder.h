#ifndef __BLDC_ENCODER_H
#define __BLDC_ENCODER_H

#include "main.h"

// 硬件相关定义：片选引脚 PA4
#define ICMU_CS_PORT    GPIOB
#define ICMU_CS_PIN     GPIO_PIN_12

// iC-MU150 相关的操作码 (Opcode)
#define ICMU_OPCODE_READ_POS    0xA6    // 读取绝对位置数据的指令
#define ICMU_OPCODE_READ_REG    0x80    // 读取寄存器的基础指令
#define ICMU_OPCODE_WRITE_REG   0x40    // 写入寄存器的基础指令

// 编码器分辨率定义 (根据你在 iC-MU 内部 EEPROM 的配置来决定)
// 这里假设是 18位 单圈绝对分辨率 (2^18 = 262144)
#define ENCODER_MAX_RES         262144.0f  

// 函数声明
void ICMU150_Init(void);
float Read_iCMU150_Mechanical_Angle(void);
uint32_t Read_iCMU150_RawData(void);

#endif /* __BLDC_ENCODER_H */