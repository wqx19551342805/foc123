#include "bldc_encoder.h"
#include <stdio.h> // 用于串口 printf 调试



// 外部引用你的 SPI1 句柄
extern SPI_HandleTypeDef hspi2;

/**
  * @brief  微秒级粗延时，用于确保 CS 信号的建立和保持时间
  */
static void delay_us(uint16_t us)
{
    // STM32G4 170MHz主频下简单的循环延时 (仅做极短延时使用)
    uint32_t count = us * (170 / 5); 
    while(count--);
}

/**
  * @brief  初始化片选引脚的默认状态
  */
void ICMU150_Init(void)
{
    // 确保开机时片选是拉高的 (取消选中状态)
    HAL_GPIO_WritePin(ICMU_CS_PORT, ICMU_CS_PIN, GPIO_PIN_SET);
    
    // 给芯片一点初始化时间
    HAL_Delay(10); 
}

/**
  * @brief  读取 iC-MU150 的原始 24 位位置数据
  * @retval 24位的原始计数值 (0xFFFFFFFF 表示读取失败)
  */
uint32_t Read_iCMU150_RawData(void)
{
    // 根据 iC-MU 手册：发送 1 个 Opcode 字节，接着读 3 个字节 (24位)
    // 0xA6 是 Read Sensor Data 指令
    uint8_t tx_buf[4] = {ICMU_OPCODE_READ_POS, 0x00, 0x00, 0x00};
    uint8_t rx_buf[4] = {0x00, 0x00, 0x00, 0x00};
    uint32_t raw_pos = 0;

    // 1. 拉低片选 (CS)，开始通信
    HAL_GPIO_WritePin(ICMU_CS_PORT, ICMU_CS_PIN, GPIO_PIN_RESET);
    
    // 根据 iC-MU 手册，CS 拉低后需要短暂等待 (Setup time, 约数十纳秒，保险起见延时1us)
    delay_us(1);

    // 2. 发起全双工通信
    HAL_StatusTypeDef status = HAL_SPI_TransmitReceive(&hspi2, tx_buf, rx_buf, 4, 10);

    // 3. 通信结束，拉高片选 (CS)
    HAL_GPIO_WritePin(ICMU_CS_PORT, ICMU_CS_PIN, GPIO_PIN_SET);
    
    // CS 恢复的保持时间
    delay_us(1);

    // 4. 解析数据
    if (status == HAL_OK)
    {
        // 忽略 rx_buf[0] (因为发送 0xA6 时芯片刚开始响应，数据无效)
        // 提取 rx_buf[1] 到 rx_buf[3]，拼成 24 位数据 (高位在前 MSB First)
        raw_pos = (rx_buf[1] << 16) | (rx_buf[2] << 8) | rx_buf[3];
        
        // 可选：iC-MU 返回的最后几位可能是状态位或错误标志位 (Error/Warning Bits)
        // 如果你的配置中包含状态位，需要在此处将它们掩码掉
        // 例如，只取高 18 位数据作为位置值：
        // raw_pos = raw_pos >> (24 - 18); 
        
        return raw_pos;
    }
    else
    {
        // SPI 错误处理
//        printf("SPI Communication Error!\r\n");
        return 0xFFFFFFFF; 
    }
}

/**
  * @brief  获取电机的机械绝对角度
  * @retval 0.0 ~ 360.0 之间的浮点数角度
  */
float Read_iCMU150_Mechanical_Angle(void)
{
    uint32_t raw_data = Read_iCMU150_RawData();
    float angle = 0.0f;

    // 检查是否发生通信错误
    if (raw_data != 0xFFFFFFFF)
    {
        // 注意：如果你在上一步没有位移剔除状态位，这里的分母需要与你实际截取的数据位数对应
        // 比如上面如果保留了完整的提取值，就除以你配置的分辨率常量 ENCODER_MAX_RES
        angle = ((float)raw_data / ENCODER_MAX_RES) * 360.0f;
        
        // 确保数值在 0 到 360 之间
        if(angle >= 360.0f) angle = 0.0f;
        if(angle < 0.0f) angle = 0.0f;
    }
    else
    {
        // 如果出错，返回一个能被主程序识别的错误特征值 (如 -1.0)
        angle = -1.0f;
    }

    return angle;
}