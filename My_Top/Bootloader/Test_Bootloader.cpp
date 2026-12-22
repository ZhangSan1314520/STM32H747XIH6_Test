#include "Test_Bootloader.hpp"



RAM_D1_BUF uint8_t Boot_DMA_RxBuff[50]={};
volatile uint32_t RX_CNT_ALL = 0;

void My_Bootloader_Callback(UART_HandleTypeDef *huart, uint16_t Size)
{
    RX_CNT_ALL += Size; // 累计接收字节数
    HAL_UARTEx_ReceiveToIdle_DMA(huart, Boot_DMA_RxBuff, sizeof(Boot_DMA_RxBuff));
    __HAL_DMA_DISABLE_IT(huart->hdmarx, DMA_IT_HT);
}



void Bootloader_Init(UART_HandleTypeDef *huart)
{
    huart->RxEventCallback = My_Bootloader_Callback; //绑定Bootloader串口3回调函数
    HAL_UART_AbortReceive(huart);  // 清除残留状态和错误指针 防止第一次接受到错误数据
    HAL_UARTEx_ReceiveToIdle_DMA(huart, Boot_DMA_RxBuff, sizeof(Boot_DMA_RxBuff));
    __HAL_DMA_DISABLE_IT(huart->hdmarx, DMA_IT_HT); // 禁止半传输中断
}







