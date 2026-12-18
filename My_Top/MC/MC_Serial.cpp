// #include "MotorController.hpp"
#include "MC_Serial.hpp"

Serial sr_logger;
Serial sr_console;
Serial sr_rs422_1;
Serial sr_rs422_2;

static void handle_logger_msg(DataPack_t *pack, Serial *serial, void *args);
static void handle_console_msg(DataPack_t *pack, Serial *serial, void *args);
static void handle_re422_1msg(DataPack_t *pack, Serial *serial, void *args);
static void handle_re422_2msg(DataPack_t *pack, Serial *serial, void *args);


void MC_Serial::init(void)
{
    /* vofa+串口初始化 */
    sr_logger.init_with_default("logger", Vofa_huart);
    sr_logger.register_rx_msg_handler(handle_logger_msg, NULL);

    /* 控制台打印串口初始化 */
    sr_console.init_with_default("console", CLI_huart);
    sr_console.register_rx_msg_handler(handle_console_msg, NULL);

    /* RS422 串口（发送） */
    sr_rs422_1.init_with_default("rs422_1", RS422_1_huart);
    sr_rs422_1.register_rx_msg_handler(handle_re422_1msg, NULL);

    sr_rs422_2.init_with_default("rs422_2", RS422_2_huart);
    sr_rs422_2.register_rx_msg_handler(handle_re422_2msg, NULL);
}

extern "C" int printf_(const char *format, ...) // 替代标准printf，将格式化输出重定向到控制台串口
{
    // extern Serial sr_console;
    uint8_t *print_buf = (uint8_t *)pvPortMalloc(SERIAL_PRINT_SIZE);

    if (print_buf == NULL)
        return -1;

    va_list args;
    va_start(args, format);
    int len = vsnprintf((char *)print_buf, SERIAL_PRINT_SIZE, format, args);
    va_end(args);

    bool status;
    for (uint8_t i = 0; i < 100; i++)
    {
        status = sr_console.send_data(print_buf, len);
        if (status)
            break;
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    if (!status)
        len = -1;

    vPortFree(print_buf);

    return len;
}

extern "C" int println(const char *format, ...) // 替代标准printf，将格式化输出重定向到控制台串口
{
    // extern Serial sr_console;
    uint8_t *print_buf = (uint8_t *)pvPortMalloc(SERIAL_PRINT_SIZE);

    if (print_buf == NULL)
        return -1;

    va_list args;
    va_start(args, format);
    int len = vsnprintf((char *)print_buf, SERIAL_PRINT_SIZE, format, args);
    va_end(args);

    bool status;
    for (uint8_t i = 0; i < 100; i++)
    {
        status = sr_console.send_data(print_buf, len);
        if (status)
            break;
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    status &= sr_console.send_data((uint8_t *)"\r\n", 2);
    len += 2;
    if (!status)
        len = -1;

    vPortFree(print_buf);

    return len;
}

static void handle_console_msg(DataPack_t *pack, Serial *serial, void *args) // 用于实现交互式命令行界面 打印等操作
{
    CLI_Module *mcli = CLI_Module::get_cli_module(&sr_console);

    if (mcli == NULL)
        return;

    mcli->receive_data(pack->pData, pack->size);
}

static void handle_logger_msg(DataPack_t *pack, Serial *serial, void *args) //串口2 VoFA的回调
{
    // vofa1.on_recv(pack->pData, pack->size);//转发给自定义解析任务
}


// ── xlink 接收环形队列（回调写入，任务读取）──
// 一次回调里可能粘了多帧（如 29 字节 = 两帧），
// 用环形队列逐帧缓存，避免后一帧覆盖前一帧
volatile uint8_t xlink_frame1_head = 0;
volatile uint8_t xlink_frame1_tail = 0;
xlink_msg_t xlink_frame1_queue[XLINK_FRAME_QUEUE_MAX];

volatile uint8_t xlink_frame2_head = 0;
volatile uint8_t xlink_frame2_tail = 0;
xlink_msg_t xlink_frame2_queue[XLINK_FRAME_QUEUE_MAX];

static void handle_re422_1msg(DataPack_t *pack, Serial *serial, void *args) //RS422的回调
{   
    // 逐字节喂 xlink 解析器，收到完整帧就入队
    for (uint16_t i = 0; i < pack->size; i++)
    {
        xlink_msg_t tmp;
        if (xlink_parse_char(XLINK_CHANNEL_0, pack->pData[i], &tmp, NULL))
        {
            // 入队（环形缓冲）：先算下一个写位置，判断队列满没满
            uint8_t next = (uint8_t)(xlink_frame1_head + 1) % XLINK_FRAME_QUEUE_MAX;
            if (next != xlink_frame1_tail)   // next 没追上 tail = 没满
            {
                xlink_frame1_queue[xlink_frame1_head] = tmp;  // 存进 head 指向的格子
                xlink_frame1_head = next;                     // head 前进一格
            }
            // 队列满则丢弃最新帧，不覆盖还没读的旧帧
        }
    }

}


static void handle_re422_2msg(DataPack_t *pack, Serial *serial, void *args) //RS422的回调
{   
    // 逐字节喂 xlink 解析器，收到完整帧就入队

    for (uint16_t i = 0; i < pack->size; i++)
    {
        xlink_msg_t tmp;
        if (xlink_parse_char(XLINK_CHANNEL_0, pack->pData[i], &tmp, NULL)) //????
        {

            // 入队（环形缓冲）：先算下一个写位置，判断队列满没满
            uint8_t next = (uint8_t)(xlink_frame2_head + 1) % XLINK_FRAME_QUEUE_MAX;
            if (next != xlink_frame2_tail)   // next 没追上 tail = 没满
            {
                xlink_frame2_queue[xlink_frame2_head] = tmp;  // 存进 head 指向的格子
                xlink_frame2_head = next;                     // head 前进一格
            }
            // 队列满则丢弃最新帧，不覆盖还没读的旧帧
        }
    }

}


