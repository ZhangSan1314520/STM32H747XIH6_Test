# ============================================================
#  user.mk  —  用户自定义源码 + C++ 编译支持
# ============================================================
#  本文件由 CM7/Makefile 与 CM4/Makefile 在末尾 include。
#  CubeMX 重新 Generate Code 不会覆盖本文件；生成后只需确认
#  两个 Makefile 末尾仍保留  "-include ../user.mk" 这一行即可。
#
#  用法：往 My_Top/ 或 Lib/ 里任意层级子目录丢 .cpp/.c/.hpp/.h，
#        自动扫描编译，无需手动登记文件或 include 路径。
# ============================================================

# ---- 1. 自动扫描 My_Top/ 和 Lib/ 下所有子目录 ----
# find 递归找所有目录，自动转成 -I 路径。以后新建任意层级子目录，零配置直接能编。
USER_DIRS := $(shell find ../../My_Top ../../Lib -type d 2>/dev/null)

# ---- 2. 头文件搜索路径（追加到 C_INCLUDES） ----
C_INCLUDES += $(addprefix -I,$(USER_DIRS))

# ---- 3. 自动收集用户源码（递归所有层级的 .c 和 .cpp） ----
# My_Top 是 M7 的应用层代码（依赖 usart/tim/gpio 等 M7 外设），只编给 CM7；
# Lib 里也有 serial 等模块依赖 usart.h，同样只编给 CM7。
# 因此 My_Top 和 Lib 目前都只在 CM7 下收集，CM4 不编任何用户代码。
# 等 M4 真正要独立跑纯算法时，再把不依赖外设的那部分单独放开。
ifeq ($(filter -DCORE_CM7,$(C_DEFS)),-DCORE_CM7)
USER_C_SOURCES   += $(shell find ../../My_Top ../../Lib -name '*.c'   2>/dev/null)
USER_CXX_SOURCES += $(shell find ../../My_Top ../../Lib -name '*.cpp' 2>/dev/null)
endif

# 排除 build 目录（理论上不会匹配到，保险起见）
USER_C_SOURCES := $(filter-out %/build/%,$(USER_C_SOURCES))
USER_CXX_SOURCES := $(filter-out %/build/%,$(USER_CXX_SOURCES))

# 排除尚未适配 H747 的文件（G474 遗留）：
#  - My_InternalFlash：G4 内部 Flash HAL，H7 机制不同，待重写
USER_CXX_SOURCES := $(filter-out %/My_InternalFlash.cpp,$(USER_CXX_SOURCES))
USER_C_SOURCES := $(filter-out %/My_InternalFlash.c,$(USER_C_SOURCES))

# 追加进 C_SOURCES（供 vpath 和 objects 列表使用）
C_SOURCES += $(USER_C_SOURCES)

# 关键：为新增的 .c 源文件目录补 vpath，确保 make 能找到它们。
# 原有的 vpath %.c 在 Makefile 里只列了 CubeMX 生成文件的目录，
# 不含 My_Top/Lib 下的子目录。
vpath %.c $(sort $(dir $(USER_C_SOURCES)))

# ---- 4. C++ 编译器 ----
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

# ---- 5. C++ 目标文件 + vpath ----
CXX_OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(USER_CXX_SOURCES:.cpp=.o)))
vpath %.cpp $(sort $(dir $(USER_CXX_SOURCES)))

# 全部对象（C + C++ + 汇编）
OBJECTS += $(CXX_OBJECTS)

# ---- 6. 编译规则：.cpp -> .o ----
$(BUILD_DIR)/%.o: %.cpp Makefile ../user.mk | $(BUILD_DIR)
	$(CXX) -c $(CXXFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.cpp=.lst)) $< -o $@

# ---- 7. 链接：改用 g++，确保 C++ 运行时/标准库符号能解析 ----
# 这里重定义 elf 链接规则（覆盖 Makefile 原规则，用 g++ 链接）。
# make 会提示 "overriding recipe" 警告，属正常现象，不影响结果。
LDFLAGS += -lstdc++
$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	$(CXX) $(OBJECTS) $(LDFLAGS) -o $@
	$(SZ) $@
