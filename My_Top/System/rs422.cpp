#include "rs422.hpp"
#include <cstring>


RS422 *RS422::rs422_list[4] = {nullptr};
uint8_t RS422::rs422_num = 0;

RS422 rs422_1(RS422_1_huart);
RS422 rs422_2(RS422_2_huart);


void RS422::rs422_init()
{
    if (rs422_huart->hdmarx == nullptr)
    {
        Error_Handler();
    }
    rs422_huart->RxEventCallback = My_Encode_Callback;
    rs422_huart->ErrorCallback = My_Encode_ErrorCallback;
    if (HAL_UARTEx_ReceiveToIdle_DMA(rs422_huart, rs422.rx_buf, sizeof(rs422.rx_buf)) != HAL_OK)
    {
        Error_Handler();
    }
    __HAL_DMA_DISABLE_IT(rs422_huart->hdmarx, DMA_IT_HT);
}


void RS422::My_Encode_Callback(UART_HandleTypeDef *huart, uint16_t Size)
{
    for (uint8_t i = 0; i < rs422_num; i++)
    {
        if (rs422_list[i] != nullptr && rs422_list[i]->rs422_huart == huart)
        {
            rs422_list[i]->Encode_Callback(huart, Size);
            return;
        }
    }
}


void RS422::My_Encode_ErrorCallback(UART_HandleTypeDef *huart)
{
    for (uint8_t i = 0; i < rs422_num; i++)
    {
        RS422 *e = rs422_list[i];
        if (e == nullptr || e->rs422_huart != huart) continue;
        e->rs422.error = 3;

        if (huart->RxState != HAL_UART_STATE_READY) return;
        __HAL_UART_CLEAR_FLAG(huart, UART_CLEAR_OREF | UART_CLEAR_NEF | UART_CLEAR_FEF | UART_CLEAR_PEF);
        __HAL_UART_SEND_REQ(huart, UART_RXDATA_FLUSH_REQUEST);

        if (HAL_UARTEx_ReceiveToIdle_DMA(huart, e->rs422.rx_buf, sizeof(e->rs422.rx_buf)) == HAL_OK)
        {
            __HAL_DMA_DISABLE_IT(huart->hdmarx, DMA_IT_HT);
        }
        else
        {
            e->rs422.error = 4;
        }
        return;
    }
}


void RS422::Encode_Callback(UART_HandleTypeDef *huart, uint16_t Size)
{
    if (huart != rs422_huart) return;

    rs422.error = 0;
    rs422.rcv_cnt++;

    HAL_UARTEx_ReceiveToIdle_DMA(rs422_huart, rs422.rx_buf, sizeof(rs422.rx_buf));
    __HAL_DMA_DISABLE_IT(rs422_huart->hdmarx, DMA_IT_HT);
}


void RS422::rs422_send_data(uint8_t *data, uint16_t len)
{
    if (data == nullptr || len == 0) return;
    HAL_UART_Transmit_DMA(rs422_huart, data, len);
}


void RS422::rs422_read_data(uint8_t *data, uint16_t len)
{
    if (data == nullptr || len == 0) return;
    memcpy(data, rs422.rx_buf, len);
}
