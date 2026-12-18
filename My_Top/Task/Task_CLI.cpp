#include "My_CLI.hpp"

CLI_Module cli_console;  // 全局CLI实例

void Task_CLI(void *argument)
{
    cli_console.init("FOC_ZGJ");                       // CLI终端名称
    cli_console.bind_write_data(&sr_console);       // 绑定串口1

    // 注册命令
    CLI_Module::add_command_to_all("reset", "reset", true, NULL, reset);//驱动板重启

    CLI_Module::start_all();  // 启动所有CLI
    printf("CLI栈剩余:%d\r\n", uxTaskGetStackHighWaterMark(NULL));
    vTaskDelete(NULL);
}







