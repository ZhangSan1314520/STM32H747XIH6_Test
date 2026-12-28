#pragma once
#include <stdint.h>
#include <string.h>
#include "spi.h"
#include "bsp.hpp"


#define SPI_TIMEOUT_MS   500        // 单次收发超时（毫秒）
#define SPI_DUMMY_BYTE   0x91       // 只读时发的哑字节，用来驱动时钟
#define SPI_CHUNK        32        // 内部拆包长度，避免大数组占栈

// ============================================================
// 核心：全双工读写。发 len 个字节的同时收 len 个字节。
//   回环模式（PB5 接 PG9）：rx 内容 == tx 内容
//   正常模式（接真实器件）：rx 是器件返回的数据
//   一套代码两种用法，不区分模式
// ============================================================
bool SPI_WriteRead(const uint8_t *tx, uint8_t *rx, uint16_t len);

// 只写不看收。内部照样把收的排空，避免脏数据残留（详见 cpp 注释）
bool SPI_Write(const uint8_t *tx, uint16_t len);

// 只读。内部发 SPI_DUMMY_BYTE 驱动时钟，收回来的放 rx
bool SPI_Read(uint8_t *rx, uint16_t len);

// 回环自测：发已知序列，校验收回来的一致。接真实器件时不要调
bool SPI_LoopbackTest(void);
