#pragma once  // 保证头文件只被编译一次，防止头文件被重复引用

#include "FreeRTOS.h"
#include "task.h"
#include <string.h>
#include <cstdlib>
#include "CLI_Module.hpp"
#include "MC_Serial.hpp"

void reset(EmbeddedCli *cli, char *args, void *context); //复位系统



