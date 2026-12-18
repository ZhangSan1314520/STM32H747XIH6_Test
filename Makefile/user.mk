# ============================================================
#  user.mk  —  用户自定义源码 + C++ 编译支持
# ============================================================
#  本文件由 CM7/Makefile 与 CM4/Makefile 在末尾 include。
#  CubeMX 重新 Generate Code 不会覆盖本文件；生成后只需确认
#  两个 Makefile 末尾仍保留  "-include ../user.mk" 这一行即可。
#
#  用法：往 My_Top/ 或 Lib/ 里丢 .cpp/.c/.hpp/.h，直接编译，
#        无需再手动登记文件。
# ============================================================

# ---- 1. 头文件搜索路径（追加到 C_INCLUDES） ----
C_INCLUDES += \
  -I../../My_Top \
  -I../../My_Top/Task \
  -I../../My_Top/System \
  -I../../My_Top/MC \
  -I../../My_Top/EEPROM \
  -I../../My_Top/Modules \
  -I../../My_Top/Xlink \
  -I../../My_Top/Bootloader \
  -I../../Lib \
  -I../../Lib/serial \
  -I../../Lib/parameter \
  -I../../Lib/compute \
  -I../../Lib/compute/pid \
  -I../../Lib/compute/filter \
  -I../../Lib/compute/wave \
  -I../../Lib/uorb \
  -I../../Lib/ulog \
  -I../../Lib/embedded-cli \
  -I../../Lib/protocol \
  -I../../Lib/protocol/xlink

# ---- 2. 自动收集用户源码（.c 和 .cpp 通配符） ----
USER_C_SOURCES += $(wildcard ../../My_Top/**/*.c ../../Lib/**/*.c)
USER_CXX_SOURCES += $(wildcard ../../My_Top/**/*.cpp ../../Lib/**/*.cpp)

# 排除 build 目录（理论上不会匹配到，保险起见）
USER_C_SOURCES := $(filter-out %/build/%,$(USER_C_SOURCES))
USER_CXX_SOURCES := $(filter-out %/build/%,$(USER_CXX_SOURCES))

# 追加进 C_SOURCES（供 vpath 和 objects 列表使用）
C_SOURCES += $(USER_C_SOURCES)

# ---- 3. C++ 编译器 ----
ifdef GCC_PATH
CXX = $(GCC_PATH)/$(PREFIX)g++
else
CXX = $(PREFIX)g++
endif

# C++ 编译选项：复用 MCU/defines/includes，去掉 C 专属警告
CXXFLAGS = $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT) \
  -Wall -fdata-sections -ffunction-sections \
  -fno-rtti -fno-exceptions
ifeq ($(DEBUG), 1)
CXXFLAGS += -g -gdwarf-2
endif
CXXFLAGS += -MMD -MP -MF"$(@:%.o=%.d)"

# ---- 4. C++ 目标文件 + vpath ----
CXX_OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(USER_CXX_SOURCES:.cpp=.o)))
vpath %.cpp $(sort $(dir $(USER_CXX_SOURCES)))

# 全部对象（C + C++ + 汇编）
OBJECTS += $(CXX_OBJECTS)

# ---- 5. 编译规则：.cpp -> .o ----
$(BUILD_DIR)/%.o: %.cpp Makefile ../user.mk | $(BUILD_DIR)
	$(CXX) -c $(CXXFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.cpp=.lst)) $< -o $@

# ---- 6. 链接：改用 g++，确保 C++ 运行时/标准库符号能解析 ----
# 保留原链接脚本与 -lc/-lm，追加 C++ 标准库
LDFLAGS += -lstdc++
$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	$(CXX) $(OBJECTS) $(LDFLAGS) -o $@
	$(SZ) $@
