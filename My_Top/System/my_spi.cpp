#include "my_spi.hpp"

// ============================================================
// SPI1 读写封装


// 全双工核心收发。回环时 rx == tx；接器件时 rx 是器件返回值
bool SPI_WriteRead(const uint8_t *tx, uint8_t *rx, uint16_t len)
{
    if (tx == nullptr || rx == nullptr || len == 0)
    {
        return false;
    }
    if (HAL_SPI_TransmitReceive(SPI_DEV, tx, rx, len, SPI_TIMEOUT_MS) != HAL_OK)
    {
        return false;
    }
    return true;
}


// 只写。收进来的数据照样排空（丢弃），不留脏数据
bool SPI_Write(const uint8_t *tx, uint16_t len)
{
    if (tx == nullptr || len == 0)
    {
        return false;
    }
    uint8_t rx_dummy[SPI_CHUNK]; // 拆包收，避免长数据占大栈
    uint16_t done = 0;
    while (done < len)
    {
        uint16_t n = len - done;
        if (n > SPI_CHUNK) n = SPI_CHUNK;
        if (HAL_SPI_TransmitReceive(SPI_DEV, &tx[done], rx_dummy,
                                    n, SPI_TIMEOUT_MS) != HAL_OK)
        {
            return false;
        }
        done += n;
    }
    return true;
}


// 只读。发哑字节驱动时钟，收到的存进 rx
bool SPI_Read(uint8_t *rx, uint16_t len)
{
    if (rx == nullptr || len == 0)
    {
        return false;
    }
    uint8_t tx_dummy[SPI_CHUNK];
    memset(tx_dummy, SPI_DUMMY_BYTE, SPI_CHUNK); // 全填 0xFF，对多数器件是安全的空操作
    uint16_t done = 0;
    while (done < len)
    {
        uint16_t n = len - done;
        if (n > SPI_CHUNK) n = SPI_CHUNK;
        if (HAL_SPI_TransmitReceive(SPI_DEV, tx_dummy, &rx[done],
                                    n, SPI_TIMEOUT_MS) != HAL_OK)
        {
            return false;
        }
        done += n;
    }
    return true;
}


bool SPI_LoopbackTest(void)
{
    const uint8_t tx[8] = {0xA5, 0x5A, 0x00, 0xFF, 0x12, 0x34, 0x56, 0x78};
    uint8_t rx[8] = {0};

    if (!SPI_WriteRead(tx, rx, sizeof(tx)))
    {
        return false; // 收发超时或出错
    }
    return memcmp(tx, rx, sizeof(tx)) == 0; //判断是否一致 0表示一致
}








