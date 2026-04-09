# NOTE: 必须用 gmake 而非 make
# 适配 lab5 目录：删除对上层 filesys 的依赖，调整路径为当前目录

ifndef MAKEFILE_FILESYS
MAKEFILE_FILESYS := yes

# 1. 调整路径：指向正确的 threads 目录（根据你的实际目录结构修改！）
# 假设 lab5 与 threads 同级，即 ../threads 有效；若 lab5 在 threads 下，改为 ./threads
THREADS_DIR := ../threads
include $(THREADS_DIR)/Makefile.local

# 2. 包含当前目录的 Makefile.local（替代原 filesys/Makefile.local）
include ./Makefile.local

# 3. 保留原有的依赖和通用规则（路径调整为当前目录）
include ../Makefile.dep
include ../Makefile.common

endif # MAKEFILE_FILESYS
