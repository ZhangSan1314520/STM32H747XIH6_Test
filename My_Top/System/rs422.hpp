#pragma once

#include "bsp.hpp"


typedef struct
{
    uint8_t rx_buf[50];
    uint8_t tx_buf[1];

    float theta;
    uint32_t rcv_cnt;
    uint8_t error;
} rs422_data_t;


class RS422
{

public:

    // 构造函数
    RS422(UART_HandleTypeDef *huart): rs422_huart(huart)
    {
        rs422.rcv_cnt = 0;
        rs422.error = 0;
        if(rs422_num < 4)
        {
            rs422_list[rs422_num] = this;

            rs422_num++;
        }
    }

    void rs422_init(); // 初始化：开启 UART DMA 空闲中断接收
    void rs422_send_data(uint8_t *data, uint16_t len); // 发送数据位置请求命令
    void rs422_read_data(uint8_t *data, uint16_t len); // 获取当前编码器角度（弧度）
    


private:
    static uint8_t rs422_num;
    static RS422 *rs422_list[4];
    static void My_Encode_Callback(UART_HandleTypeDef *huart,uint16_t Size); //给HAL用的 静态桥接函数
    void Encode_Callback(UART_HandleTypeDef *huart,uint16_t Size); //真正处理函数
    static void My_Encode_ErrorCallback(UART_HandleTypeDef *huart); // 通信错误恢复
    rs422_data_t rs422;
    UART_HandleTypeDef *rs422_huart;

};

extern RS422 rs422_1;
extern RS422 rs422_2;


