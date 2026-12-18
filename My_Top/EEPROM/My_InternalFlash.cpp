#include "My_InternalFlash.hpp"

My_InternalFlash InternalFlash0 = {};


// ── 擦除单页 ──
// page_addr: 页起始地址，必须 2KB 对齐（如 0x08010000）
HAL_StatusTypeDef My_InternalFlash::erase_page(uint32_t page_addr)
{
    // 边界检查：地址必须在 Flash 范围内且页对齐
    if (page_addr < FLASH_BASE_ADDR || page_addr > FLASH_END_ADDR) return HAL_ERROR;
    if ((page_addr % FLASH_PAGE_SIZE) != 0) return HAL_ERROR;

    // 解锁 Flash
    HAL_FLASH_Unlock();

    // 配置擦除参数：按页擦除
    FLASH_EraseInitTypeDef erase_init = {};
    erase_init.TypeErase   = FLASH_TYPEERASE_PAGES; // 擦除类型：按页擦除
    erase_init.Page        = (page_addr - FLASH_BASE_ADDR) / FLASH_PAGE_SIZE; //第几页开始擦除
    erase_init.NbPages     = 1;

    // Bank 选择：地址在 Bank2 范围则选 Bank2
    if (page_addr >= 0x08040000)
        erase_init.Banks = FLASH_BANK_2;
    else
        erase_init.Banks = FLASH_BANK_1;

    // 执行擦除
    uint32_t page_error = 0;
    HAL_StatusTypeDef res = HAL_FLASHEx_Erase(&erase_init, &page_error);

    // 锁定 Flash
    HAL_FLASH_Lock();

    return res;
}


// ── 擦除连续多页 ──
// start_addr ~ end_addr: 擦除地址范围（含首尾所在页）
HAL_StatusTypeDef My_InternalFlash::erase_pages(uint32_t start_addr, uint32_t end_addr)
{
    // 边界检查
    if (start_addr < FLASH_BASE_ADDR || end_addr > FLASH_END_ADDR) return HAL_ERROR;
    if (start_addr > end_addr) return HAL_ERROR;

    // 对齐到页边界：起始地址向下取整，结束地址向上取整
    uint32_t start_page = start_addr & ~(FLASH_PAGE_SIZE - 1);
    uint32_t end_page   = (end_addr + FLASH_PAGE_SIZE - 1) & ~(FLASH_PAGE_SIZE - 1);

    // 逐页擦除
    for (uint32_t addr = start_page; addr < end_page; addr += FLASH_PAGE_SIZE)
    {
        HAL_StatusTypeDef res = erase_page(addr);
        if (res != HAL_OK) return res;
    }

    return HAL_OK;
}


// ── 写数据到 Flash ──
// addr: 目标地址（必须 8 字节对齐）
// data: 数据指针
// size: 字节数（必须 8 的倍数）
// 注意：写入前必须先擦除对应页，且 Flash 只能 1→0，不能 0→1
HAL_StatusTypeDef My_InternalFlash::write(uint32_t addr, const uint8_t *data, uint32_t size)
{
    // 边界检查
    if (addr < FLASH_BASE_ADDR || (addr + size - 1) > FLASH_END_ADDR) return HAL_ERROR;
    if ((addr % 8) != 0) return HAL_ERROR;   // 地址必须 8 字节对齐
    if ((size % 8) != 0) return HAL_ERROR;   // 大小必须 8 字节对齐

    // 解锁 Flash
    HAL_FLASH_Unlock();

    // 按双字（8 字节）写入
    for (uint32_t i = 0; i < size; i += 8)
    {
        // 将 8 字节数据拼成 uint64_t（小端序）
        uint64_t doubleword = 0;
        memcpy(&doubleword, data + i, 8);

        HAL_StatusTypeDef res = HAL_FLASH_Program(FLASH_TYPEPROGRAM_DOUBLEWORD, addr + i, doubleword);
        if (res != HAL_OK)
        {
            HAL_FLASH_Lock();
            return res;
        }
    }

    // 锁定 Flash
    HAL_FLASH_Lock();

    return HAL_OK;
}


// ── 从 Flash 读数据 ──
// 内部 Flash 是内存映射的，直接 memcpy 即可，无需解锁
HAL_StatusTypeDef My_InternalFlash::read(uint32_t addr, uint8_t *data, uint32_t size)
{
    // 边界检查
    if (addr < FLASH_BASE_ADDR || (addr + size - 1) > FLASH_END_ADDR) return HAL_ERROR;

    // 直接内存读取
    memcpy(data, (const void *)addr, size);

    return HAL_OK;
}
