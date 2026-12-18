# E5: Verilator RTL Simulation Setup & Review Notes

本目录归档 ysyx v24.07 E5 阶段的工具链骨架、通用 RTL 模板与复习笔记。编译产物（`obj_dir/`）与波形文件（`*.fst` / `*.vcd`）由 `.gitignore` 排除，不入库。

## 1. 环境与版本
- **Verilator**：`5.008`（源码克隆在 `ysyx-workbench/` 之外的平级目录编译安装，避免被工作仓库追踪）。
- **GTKWave**：用于查看 `.fst` 波形（相比 `.vcd` 体积更小）。
- **验证案例**：双控开关 `f = a ^ b`（异或 XOR），20 拍随机激励 + `assert` 自动校验 + `wave.fst` 导出。

## 2. Makefile 逐项速查
```makefile
TOPNAME = top
VSRCS = \$(wildcard vsrc/*.v)
CSRCS = \$(wildcard csrc/*.cpp)
BIN = ./obj_dir/V\$(TOPNAME)

.PHONY: all sim wave clean

all:
	verilator --lint-only -Wall --top-module (TOPNAME) (VSRCS)
	verilator --cc --exe --build --trace-fst -j 0 --top-module \$(TOPNAME) (VSRCS) (CSRCS)

sim: all
	\$(call git_commit, "sim RTL") # DO NOT REMOVE THIS LINE!!!
	\$(BIN)

wave:
	gtkwave wave.fst

clean:
	rm -rf obj_dir wave.fst

include ../Makefile
```
- **变量定义与引用**：`TOPNAME = top` 定义变量，用 `$(TOPNAME)` 展开；修改顶层模块名时只需改这一处。
- **`$(wildcard pattern)`**：自动展开匹配通配符的文件列表（如 `vsrc/` 下所有 `.v` 文件）。
- **`.PHONY`**：声明伪目标，防止目录下恰好存在同名文件（如 `clean` 或 `sim`）时 `make` 误判为“已最新”而不执行命令。
- **目标依赖 `sim: all`**：执行 `make sim` 前会先执行 `all`；若静态检查或编译报错，后续提交与运行不会继续。
- **缩进规则**：每个目标下方的命令行必须以 **Tab** 开头，不能用空格替代。
- **`include ../Makefile` 与 `$(call git_commit, "sim RTL")`**：引入上层框架定义的 `git_commit` 函数，在 `ysyx-workbench` 中自动向 `tracer-ysyx` 分支写入追踪提交（在本归档目录中仅作备份参考，不直接执行）。

## 3. Verilator 常用参数
- `--lint-only -Wall`：只做静态代码检查并开启全部警告，不生成仿真代码。
- `--cc`：将 Verilog 编译为 C++ 模型类（顶层模块 `top` 对应生成 `Vtop`）。
- `--exe`：把 C++ 测试驱动（`csrc/main.cpp`）一并纳入编译链接。
- `--build`：自动调用 `make` 构建可执行文件 `./obj_dir/V<TOPNAME>`。
- `--trace-fst`：启用 `.fst` 波形跟踪支持。
- `-j 0`：自动按 CPU 核心数并行编译。
- `--top-module <name>`：显式指定唯一顶层模块，避免目录下存在多个独立模块（如 `example.v` 与 `top.v`）时触发 `MULTITOP` 警告。

## 4. C++ 驱动（`csrc/main.cpp`）最小三段式（按 C 视角理解）
1. **初始化**：创建 `VerilatedContext`、实例化 `Vtop`（可类比 `malloc` 出电路结构体指针 `top`），绑定 `VerilatedFstC` 并打开 `wave.fst`。
2. **主循环**：给输入端口赋值（`top->a = a;`），调用 `top->eval()` 重新计算组合逻辑与输出，用 `assert(...)` 校验结果，再调用 `tfp->dump(i)` 与 `contextp->timeInc(1)` 记录当前时刻波形。循环务必设有限拍数上限，避免波形撑爆磁盘。
3. **收尾释放**：调用 `tfp->close()`，用 `delete`（类比 `free`）释放对象。

## 5. 抽象层级备忘
- **ISA 级模拟器**（`sEMU` / `minirvEMU` / NEMU）：按指令集手册推进架构状态（`pc`、`gpr`、内存），速度快，C1–C2 阶段作为 DiffTest 参考模型（REF）。
- **微架构级模拟器**（ChampSim / gem5）：建模流水线、分支预测器与 Cache 策略，用于评估 IPC / MPKI。
- **RTL 级仿真器**（Verilator + Verilog）：逐信号与时钟沿仿真硬件模块，作为被测设计（DUT）。

## 6. 本阶段踩坑记录
- `MULTITOP` 警告：同时传入多个未互相例化的 `.v` 文件且未指定 `--top-module` 时触发；在 `--lint-only` 和编译命令中统一加上 `--top-module $(TOPNAME)` 即可，不必全局屏蔽 `-Wno-MULTITOP`。
- `obj_dir/` 入库问题：需在 `.gitignore` 中忽略 `obj_dir/`、`*.fst` 与 `*.vcd`，防止生成的中间 C++ 代码污染提交历史。
