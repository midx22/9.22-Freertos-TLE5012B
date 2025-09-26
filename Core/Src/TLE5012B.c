#include "TLE5012B.h"
#include "cmsis_os.h" // For osDelay
#include "spi.h"      // For hardware SPI

/* 外部SPI句柄 */
extern SPI_HandleTypeDef hspi1;

/**
 * @brief  TLE5012B初始化函数 (硬件SPI模式)
 * @param  无
 * @retval 无
 */
void TLE5012B_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    /* 使能GPIOA时钟 */
    __HAL_RCC_GPIOA_CLK_ENABLE();
    
    /* 配置CS引脚为推挽输出 (手动控制) */
    GPIO_InitStruct.Pin = TLE5012B_CS_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(TLE5012B_CS_PORT, &GPIO_InitStruct);
    
    /* 初始化CS引脚状态 */
    TLE5012B_CS_HIGH();     /* CS空闲时为高 */
    
    /* 等待传感器稳定 */
    osDelay(10);
}

/**
 * @brief  读取TLE5012B寄存器数据 (软件SPI SSC模式)
 * @param  reg_addr: 寄存器地址
 * @retval 读取到的16位数据
 */
uint16_t TLE5012B_ReadRegister(uint16_t reg_addr)
{
    uint16_t tx_cmd ;
    uint16_t rx_data;
    uint16_t result = 0;
    HAL_StatusTypeDef status;
    
    /* 准备要发送的命令（寄存器地址） */
    tx_cmd = reg_addr;

    
    /* 拉低CS开始通信 */
    TLE5012B_CS_LOW();
    
    /* 在CS拉低后增加延时，确保从机准备好 */

    /* 步骤1: 使用硬件SPI发送命令 (2字节) */
    HAL_SPI_Transmit(&hspi1,  (uint8_t*)&tx_cmd, 1, HAL_MAX_DELAY);

    
    /* 步骤2: 使用硬件SPI接收数据 (2字节) */
    HAL_SPI_Receive(&hspi1, (uint8_t*)&rx_data, 1, HAL_MAX_DELAY);

    /* 拉高CS结束通信 */
    TLE5012B_CS_HIGH();
    
    /* 组合接收到的数据 */
    result = rx_data;
    
    return result;
}

/**
 * @brief  读取角度值
 * @param  无
 * @retval 角度值（度）
 */
float TLE5012B_ReadAngle(void)
{
    uint16_t raw_angle;
    float angle_deg;
    
    /* 读取角度寄存器 */
    raw_angle = TLE5012B_ReadRegister(TLE5012B_READ_ANGLE_VALUE);
    
    /* 检查通信是否失败 */
    
    /* 移除最高位（状态位） */
    raw_angle = raw_angle & 0x7FFF;
    
    /* 转换为角度值 */
    angle_deg = (float)raw_angle * 360.0f / 32768.0f;
    
    return angle_deg;
}

/**
 * @brief  读取转速值
 * @param  无
 * @retval 转速值（原始数据）
 */
uint16_t TLE5012B_ReadSpeed(void)
{
    return TLE5012B_ReadRegister(TLE5012B_READ_SPEED_VALUE);
}

/**
 * @brief  读取状态寄存器
 * @param  无
 * @retval 状态值
 */
uint16_t TLE5012B_ReadStatus(void)
{
    return TLE5012B_ReadRegister(TLE5012B_READ_STATUS);
}