#include "my_spi.hpp"

#define Poll_Or_DMA 0 //0轮询 1DMA

// SPI1 读写封装


#if Poll_Or_DMA
#include "FreeRTOS.h"
#include "semphr.h"

// DMA 完成信号量：由 HAL_SPI_TxRxCpltCallback / HAL_SPI_ErrorCallback 在中断里释放
static SemaphoreHandle_t spi_done_sem = NULL;
static volatile uint8_t  spi_dma_ok  = 0;   // 1=传输成功完成 0=失败/错误

// 只在本 SPI 外设的 DMA 收发完成回调里释放信号量，其他 SPI 实例不碰
void HAL_SPI_TxRxCpltCallback(SPI_HandleTypeDef *hspi)//发送与接收传输完成回调
{
    BaseType_t woken = pdFALSE;
    if (hspi == SPI_DEV)
    {
        spi_dma_ok = 1;
        if (spi_done_sem != NULL) xSemaphoreGiveFromISR(spi_done_sem, &woken);//释放信号量
        portYIELD_FROM_ISR(woken);//中断安全切换任务
    }
}

void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *hspi)//错误回调
{
    BaseType_t woken = pdFALSE;
    if (hspi == SPI_DEV)
    {
        spi_dma_ok = 0;
        if (spi_done_sem != NULL) xSemaphoreGiveFromISR(spi_done_sem, &woken);
        portYIELD_FROM_ISR(woken);
    }
}

// 出错/超时后把可能残留 BUSY 的 SPI 和两个 DMA 流都复位回 READY
static void spi_abort_if_busy(void)
{
    if (SPI_DEV->State != HAL_SPI_STATE_READY)
    {
        (void)HAL_SPI_Abort(SPI_DEV);
    }
}

// DMA 启动 + 阻塞等完成（带 SPI_TIMEOUT_MS 超时），成功返回 true
static bool spi_dma_xfer(const uint8_t *tx, uint8_t *rx, uint16_t len)
{
    if (spi_done_sem == NULL)
    {
        spi_done_sem = xSemaphoreCreateBinary();
        if (spi_done_sem == NULL) return false;
    }
    xSemaphoreTake(spi_done_sem, 0);   // 清掉上一次可能残留的信号
    spi_dma_ok = 0;

    if (HAL_SPI_TransmitReceive_DMA(SPI_DEV, tx, rx, len) != HAL_OK)
    {
        spi_abort_if_busy();
        return false;
    }

    if (xSemaphoreTake(spi_done_sem, pdMS_TO_TICKS(SPI_TIMEOUT_MS)) != pdTRUE)
    {
        // 等不到主机时钟/传输中途出错：复位外设，避免 DMA 句柄一直 BUSY
        spi_abort_if_busy();
        return false;
    }
    return spi_dma_ok != 0;
}
#endif


// 全双工核心收发。回环时 rx == tx；接器件时 rx 是器件返回值
bool SPI_WriteRead(const uint8_t *tx, uint8_t *rx, uint16_t len)
{
    if (tx == nullptr || rx == nullptr || len == 0) return false;
#if Poll_Or_DMA == 0
    if (HAL_SPI_TransmitReceive(SPI_DEV, tx, rx, len, SPI_TIMEOUT_MS) != HAL_OK) return false;
    return true;
#else
    return spi_dma_xfer(tx, rx, len);
#endif
}


// 只写。收进来的数据照样排空（丢弃），不留脏数据
bool SPI_Write(const uint8_t *tx, uint16_t len)
{
    if (tx == nullptr || len == 0)
    {
        return false;
    }
    uint8_t rx_dummy[SPI_CHUNK]; // 拆包收，避免长数据占大栈
    uint16_t done = 0;//当前已经发送的字节数
    while (done < len)
    {
        uint16_t n = len - done;
        if (n > SPI_CHUNK) n = SPI_CHUNK;//当前要发N个
#if Poll_Or_DMA == 0
        if (HAL_SPI_TransmitReceive(SPI_DEV, &tx[done], rx_dummy, n, SPI_TIMEOUT_MS) != HAL_OK) return false;
#else
        if (!spi_dma_xfer(&tx[done], rx_dummy, n)) return false;
#endif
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
    memset(tx_dummy, SPI_DUMMY_BYTE, SPI_CHUNK); //tx_dummy清成0xFF
    uint16_t done = 0;
    while (done < len)
    {
        uint16_t n = len - done;
        if (n > SPI_CHUNK) n = SPI_CHUNK;

#if Poll_Or_DMA == 0
        if (HAL_SPI_TransmitReceive(SPI_DEV, tx_dummy, &rx[done], n, SPI_TIMEOUT_MS) != HAL_OK) return false;
#else
        if (!spi_dma_xfer(tx_dummy, &rx[done], n)) return false;
#endif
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
