#pragma once

#include "stm32g4xx_hal.h"
#include "string.h"

// ── STM32G474 内部 Flash 参数 ──
// 总容量 512KB，双 Bank（Bank1: 0x08000000~0x0803FFFF，Bank2: 0x08040000~0x0807FFFF）
// 每页 2KB (0x800)，共 256 页
#define FLASH_PAGE_SIZE     0x800       // 每页 2KB
#define FLASH_TOTAL_SIZE    0x80000     // 总容量 512KB
#define FLASH_BASE_ADDR     0x08000000  // Flash 起始地址
#define FLASH_END_ADDR      0x0807FFFF  // Flash 结束地址
#define FLASH_PAGE_NUM      256         // 总页数


class My_InternalFlash
{
    public:
        // 擦除单页（2KB），page_addr 必须页对齐
        HAL_StatusTypeDef erase_page(uint32_t page_addr);

        // 擦除连续多页
        HAL_StatusTypeDef erase_pages(uint32_t start_addr, uint32_t end_addr);

        // 写数据到 Flash（调用前必须先擦除对应页）
        // 注意：写入字节数应为 8 的倍数（内部按双字写入）
        HAL_StatusTypeDef write(uint32_t addr, const uint8_t *data, uint32_t size);

        // 从 Flash 读数据（直接内存映射读取，无需解锁）
        HAL_StatusTypeDef read(uint32_t addr, uint8_t *data, uint32_t size);
};


extern My_InternalFlash InternalFlash0;
