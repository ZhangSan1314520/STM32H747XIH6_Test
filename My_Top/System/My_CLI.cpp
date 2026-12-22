#include "My_CLI.hpp"

void reset(EmbeddedCli *cli, char *args, void *context) //驱动板重启
{
    // 获取CLI实例
    CLI_Module *mc = CLI_Module::get_cli_module(cli);
    if (mc == NULL) return;

    // 解析参数
    const char *arg_list[CLI_MODULE_MAX_ARGS_NUM]; //数据存放区 超限只保存前CLI_MODULE_MAX_ARGS_NUM个
    int argc = CLI_Module::init_arg_list(arg_list, args);
    (void)argc;
    printf("驱动板重启\r\n");
    vTaskDelay(pdMS_TO_TICKS(100));
    HAL_NVIC_SystemReset();//复位芯片
    

}


