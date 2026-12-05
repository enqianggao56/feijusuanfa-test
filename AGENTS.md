# AGENTS.md — CutterBar STM32H743 1ms EtherCAT CSP + DC 同步开发规范

## 1. 项目画像与构建约束
- **硬件平台**：STM32H743IITx（Cortex-M7）+ DP83848 以太网 PHY；硬件原理图位于 `运动控制板240527/`（`MCU.SchDoc`、`ETH.SchDoc`、`Encoder input*.SchDoc`、`IOPORT.SchDoc`）。
- **目标伺服**：安川 Σ-XS（`"SGDXS-xxxxA0x CoE Dr"`，完整对象字典与 DC 参数以根目录 `Σ-XS伺服驱动器.pdf` 为准）及汇川 SV660N（`"InoSV660N"`）。
- **软件栈**：STM32CubeMX（`CutterBar.ioc`）+ FreeRTOS（CMSIS-RTOS v1 `cmsis_os.h`，`heap_4.c`）+ SOEM EtherCAT 主站（`CutterBar_Project(application)/EtherCAT/`）+ FreeModbus。
- **工具链与 Keil 同步**：
  - 工程在 Windows 下由 Keil MDK-ARM 编译：`CutterBar_Project(application)/MDK-ARM/CutterBar.uvprojx`，分散加载文件 `CutterBarConfig.sct`。
  - 所有 C 代码与内存对齐写法必须兼容 ARMCC / ARMCLANG（PDO 结构体严格使用 SOEM 的 `PACKED_BEGIN` / `typedef struct PACKED` / `PACKED_END`）。
  - 若新增 `.c` 文件或头文件包含路径，交付时**必须**明确列出需添加到 `CutterBar.uvprojx` 的文件路径与 Group，严禁静默破坏 Keil 编译。

---

## 2. 目录边界与修改权限
主工程根目录为 `CutterBar_Project(application)/`：

| 目录 / 文件 | 职责 | 修改权限 |
|---|---|---|
| `Application/Inc/`、`Application/Src/` | 核心业务：`app_ethercat.*`、`def_ethercat.h`、`app_motion.*`、`app_encoder.*`、`app_init.*`、`app_process.*`、`app_cfg.h`、`app_type.h` | **主要修改区** |
| `SpeedLib/` | 纯运动规划/速度曲线算法（`speedplan.c/.h`） | **按需扩展**，严禁引入 HAL 或 SOEM 头文件 |
| `EtherCAT/osal/osal.c` | SOEM 微秒级时间基准（当前基于 `htim12` 秒 + `htim5` 微秒） | **允许最小修复**（解决双定时器跨秒翻转撕裂） |
| `EtherCAT/oshw/nicdrv.c` | SOEM 底层网卡收发适配 | **仅在确认收发实时性瓶颈时最小适配** |
| `Control/Inc/`、`Control/Src/` | 外设封装（`ctrl_tim.*`、`ctrl_eth.*` 等），不含业务逻辑 | **按需扩展**（如新增 1ms DC 锁相定时器微调接口） |
| `Core/Inc/`、`Core/Src/` | CubeMX 生成代码（`tim.c`、`stm32h7xx_it.c`、`freertos.c`、`eth.c`、`FreeRTOSConfig.h`） | **仅限 `USER CODE BEGIN/END` 区间内最小修改** |
| `EtherCAT/soem/` | 上游 SOEM 协议栈源码（`ethercatmain.c`、`ethercatdc.c` 等） | **默认只读**，未经明确确认禁止修改 |
| `Drivers/`、`Middlewares/`、`Devices/`、`FreeModbus/`、`Components/`、`Datadeal/` | HAL/CMSIS、FreeRTOS 内核、外设驱动与非相关组件 | **只读，严禁顺手重构** |

---

## 3. 原生编码风格与 Golden Exemplars（Read-Before-Write）

### 3.1 标杆文件路由表
修改或新增代码前，**必须先读取**对应标杆文件，100% 对齐仓库原生风格：

| 任务类型 | 必须先读取的标杆文件 | 重点对齐项 |
|---|---|---|
| EtherCAT 主站、PDO、CiA 402 状态机 | `Application/Inc/def_ethercat.h`<br>`Application/Inc/app_ethercat.h`<br>`Application/Src/app_ethercat.c` | PDO 打包结构、SDO 配置回调、宏与枚举风格、状态机组织 |
| 飞锯/运动控制与 CSP 位置衔接 | `Application/Inc/app_motion.h`<br>`Application/Src/app_motion.c`<br>`SpeedLib/speedplan.h` | 轨迹/位置单位约定、周期更新函数接口、数据结构封装 |
| 任务创建、优先级与全局类型 | `Application/Inc/app_cfg.h`<br>`Application/Inc/app_type.h`<br>`Application/Src/app_init.c`<br>`Core/Inc/FreeRTOSConfig.h` | 任务优先级宏（`Highest_PRIO`/`Low_PRIO`）、栈宏（`High_STK_SIZE`）、IPC 风格 |
| 定时器中断、OSAL 时钟与以太网底层 | `EtherCAT/osal/osal.c`<br>`Control/Src/ctrl_tim.c`<br>`Control/Src/ctrl_eth.c`<br>`Core/Src/tim.c`<br>`Core/Src/stm32h7xx_it.c` | 硬件定时器配置、ISR 写法、ETH DMA 缓冲区段属性 |

### 3.2 风格细则（严格遵守）
- **静态状态封装约束（禁止平铺全局变量）**：每个 `.c` 模块新增的文件级静态状态必须按职责收敛为不超过 2～3 个 `static struct` 上下文（如 `sAxisCtx[ALL_OF_SLAVES]`、`sMasterCtx`），严禁平铺声明大量平行数组或零散 `static` 标志变量；结构体字段需按“仅实时任务写 / 仅非实时任务写 / 只读配置”分组注释。
- **禁止无注释魔数与隐式并发假设**：所有位掩码（如 `0x010FU`、`limit_feedback` 标志位）必须定义为语义化宏或枚举；凡涉及无锁双缓冲、`__DMB()` 内存屏障、PI 控制增益换算、以及复杂状态机分支，必须在代码旁用简短中文注释写明**设计意图、物理单位及并发安全前提**（不写“给变量赋值”这类废话注释）。
- **物理量判断红线**：涉及伺服实际位置/速度到位判断时，严禁对传感器反馈值做精确相等判断（如 `== 0`），必须使用具名容差宏。
- **文件结构与 CubeMX 分区**：保留 `/* Private define ---*/`、`/* USER CODE BEGIN PD/PTD/PM/PV/PFP/0/1/2 */` 等标准区块；头文件保护宏格式为 `#ifndef __APP_XXX_H_`；文件尾保留 `/******************************** END THE FILE *******************************/`。
- **代码格式**：Allman 风格（左大括号 `{` 单独换行）、4 空格缩进；块注释用 `/* ... */`，行内业务逻辑用中文 `// ...`。
- **函数注释头**：所有新增函数严格沿用仓库统一头注释格式：
  ```c
  /*********************************************************
  Name:    <function_name>
  Funtion: <中文简要功能说明>
  Input:   <参数说明>
  Output:  <返回值说明>
  Date:    <YYYY-MM-DD>
  Author:  <author>
  Other:   <备注>
  *********************************************************/
  ```
- **命名约定**：
  - **函数**：`snake_case` + 模块前缀（如 `ethercat_*`、`servomotor_*`、`object_dictionary_*`）。**禁止随意重命名既有对外/跨文件符号**（如历史拼写 `TargetPostion`、`ethercat_salve_communication`、`ethrecat_status_process` 等），除非方案评审明确立项重构；新增符号使用规范英文拼写。
  - **枚举**：`typedef enum { ... } eXxxYyy;`，成员采用 `前缀_PascalCase`（如 `ServoState_OperationEnabled`、`errECAT_Succ`）。
  - **结构体**：`struct PascalCase` 或 `typedef struct { ... } PascalCase;`（如 `ServoRunning`、`PDO_Output`、`struct ServoEcatCtrl`）。
  - **变量**：全局运行状态加 `g` 前缀（`gServoRunning`），消息队列加 `qMsg` 前缀（`qMsgRunningCtrl`），任务句柄用 `模块_角色_Handler`（`Ethercat_Process_Handler`），局部变量用 `snake_case`（`status_word`、`u32val`、`cycle_err_ns`）。
  - **宏**：`UPPER_SNAKE_CASE` + 分类前缀（`CONTROLWORD_COMMAND_*`、`STATUSWORD_MASK_*`、`STATUSWORD_STATE_*`）。
- **任务划分边界**：
  - `ethercat_control_process`：负责网络初始化、SDO 参数配置与非实时控制指令桥接。
  - `ethercat_pdo_process`（最高优先级 `Highest_PRIO`）：专职 1ms 周期 PDO 收发、DC 锁相补偿与 CiA 402/CSP 实时执行。
  - `ethrecat_status_process`（低优先级 `Low_PRIO`）：负责从站掉线诊断、AL Status 打印与非实时恢复，严禁抢占周期任务。

---

## 4. 现有源码已定位缺陷清单（CSP/DC 改造前必修）
以下问题均已从当前源码定位，改造涉及时必须一并修正：

1. **任务句柄绑定错位（`app_ethercat.c`）**：`ethercat_control_process()` 创建 `ethercat_pdo_process` 时错误传入了 `&Ethercat_Status_Handler`，必须修正为 `&Ethercat_Process_Handler`（否则硬件定时器 ISR 通过任务通知唤醒周期任务会失败）。
2. **实时周期任务内存在阻塞与堆释放（`app_ethercat.c`）**：当前 `ethercat_pdo_process()` 采用 `vTaskDelay(20)`，且在 `vTaskSuspendAll()` 临界区内调用 `servomotor_control()`，而后者内部直接执行了 `vPortFree()` 和 `EC_PRINT()`（串口打印）。改造为 1ms CSP 时必须彻底移除实时路径中的动态内存释放、`vTaskSuspendAll()` 与串口打印，改用静态双缓冲/原子快照传递控制目标与状态诊断信息。
3. **SDO 队列元素大小错配（`app_ethercat.c`）**：`qMsgServoReg` 创建时使用指针大小 `sizeof(struct ServoRegister *)`，但接收时写入整个结构体 `xQueueReceive(qMsgServoReg, &reg, 1)`，须改为 `sizeof(struct ServoRegister)`。
4. **PDO/SDO 配置错误（`app_ethercat.c` & `def_ethercat.h`）**：
   - `RxPdo_config[]` 与 `PDO_Output` 将极性对象 `0x607E` 映射为 16 位（`0x607E0010` / `uint16_t`），需对照 `Σ-XS伺服驱动器.pdf` 与 SV660N 手册核对位宽（标准 CiA 402 为 8 位 `0x607E0008`）并精简 CSP 必需映射（建议 TxPDO 增加 `0x603F` 错误码，检查 `IOmap[512]` 与 `PDO_Input`/`PDO_Output` 字节长度严格对齐）。
   - `object_dirctionary_speed_configuration()` 注释为 `Max Profile Velocity (607Fh)` 但实际误写入了 `0x6081`。
5. **故障复位未做边沿触发（`app_ethercat.c`）**：`servomotor_control()` 在 `FAULT` / `FAULTREACTIONACTIVE` 态每周期无条件写 `0x0080`，需改为受控的 `0 -> 1` 上升沿复位并限制重试次数，避免伺服永久卡死在故障复位态。
6. **状态监测任务局部变量未初始化（`app_ethercat.c`）**：`ethrecat_status_process()` 中的 `wkc`、`expectedWKC` 为未初始化局部变量且未与 PDO 任务共享，需改为由实时任务更新的全局/模块级原子状态变量。
7. **OSAL 时间基准存在跨秒撕裂竞争（`EtherCAT/osal/osal.c`）**：`gettimeofday()` 顺序读取 `htim12`（秒）和 `htim5`（微秒）无翻转校验，在微秒计数器溢出瞬间可能产生 1 秒倒退，须改为“读高位 → 读低位 → 重读高位对比，不一致则重读”的原子读取循环。

---

## 5. 1ms EtherCAT CSP + DC 同步硬约束 (Hard Invariants)

### 5.1 SOEM 初始化与 DC 启用时序
严禁将 `ec_configdc()` 和 `ec_dcsync0()` 放在 `ec_config_map()` 之前（修复原注释代码的错误顺序），必须按以下顺序执行：
1. `ec_init("ethercat0")` → `ec_config_init(FALSE)`。
2. 为每个从站注册 `ec_slave[i].PO2SOconfig` 回调，在 PreOP → SafeOP 过渡期通过 SDO 完成：
   - RxPDO（`0x1600` / `0x1C12`）与 TxPDO（`0x1A00` / `0x1C13`）映射；
   - 插补周期配置 `0x60C2:01 = 1`、`0x60C2:02 = -3`（表示 1ms，具体按 Σ-XS 手册核验）；
   - 同步管理器周期同步模式 `0x1C32:01` / `0x1C33:01`（若伺服需显式设为 DC-Synchron）。
3. `IOmapSize = ec_config_map(&IOmap)`，校验 `IOmapSize <= sizeof(IOmap)` 且从站 `Obits`/`Ibits` 与 `sizeof(PDO_Output)*8` / `sizeof(PDO_Input)*8` 完全一致。
4. `ec_configdc()` 探测并配置分布时钟，对支持 DC 的从站调用 `ec_dcsync0(i, TRUE, 1000000U, shift_ns)`（1ms 周期，`shift_ns` 默认取半周期 `500000U` 或按 Σ-XS 手册指定偏移）。
5. 等待全部从站进入 `EC_STATE_SAFE_OP`。
6. **DC 预热收敛**：在请求 `EC_STATE_OPERATIONAL` 前（或进入 OP 后伺服使能前），以 1ms 周期持续发送过程数据并运行 DC 锁相若干周期（例如连续稳定在微秒级误差窗口内），待时钟锁定后再允许伺服切入 `OperationEnabled`。
7. 写入 `EC_STATE_OPERATIONAL` 并轮询 `ec_statecheck()` 确认全网进入 OP，保存 `expectedWKC = (ec_group[0].outputsWKC * 2) + ec_group[0].inputsWKC`。

### 5.2 1ms 硬件定时器驱动与 PI 锁相
- **时钟驱动**：禁止使用 `vTaskDelay` 或 `osDelay` 驱动 1ms 周期。须使用独立硬件定时器产生 1ms 更新中断，在 ISR 中调用 `vTaskNotifyGiveFromISR(Ethercat_Process_Handler, &xHigherPriorityTaskWoken)` + `portYIELD_FROM_ISR()` 唤醒实时任务。
- **中断优先级红线**：该硬件定时器 NVIC 抢占优先级数值必须 `>= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY`（逻辑优先级不高于 FreeRTOS 可管理上限），否则调用 `FromISR` API 会触发断言或破坏内核队列。
- **主站跟随从站参考时钟（PI 锁相）**：每周期读取 SOEM 全局 `ec_DCtime`（int64，单位 ns），计算当前时刻相对目标周期整数倍的相位偏差 `delta`（范围 `[-cycle_ns/2, +cycle_ns/2]`），通过带积分限幅与输出限幅的 PI 算法动态微调定时器 ARR（例如单周期调整量限幅在 ±2%～±5% 以内），确保主站发包稳定锁定在 SYNC0 之前的安全窗口内。

### 5.3 单周期固定执行顺序与零阻塞红线
每个 1ms 周期唤醒后，严格按以下顺序执行：
1. **发送上一周期已算好的稳定 RxPDO**：`ec_send_processdata()`（放在周期最前端，最大程度降低发包时刻的抖动）；
2. **接收当前周期 TxPDO**：`wkc = ec_receive_processdata(EC_TIMEOUTRET)`，校验 `wkc >= expectedWKC` 并更新连续丢帧计数；
3. **DC 锁相更新**：依据 `ec_DCtime` 计算本周期相位偏差并更新下一周期定时器 ARR 补偿值；
4. **读取反馈并执行控制逻辑**：读取 `inputs[i]`（`StatusWord`、`PositionActualValue`、`ModeOfOperationDisplay` 等），运行 CiA 402 状态机与飞锯/运动规划 CSP 目标位置更新；
5. **写入下周期指令缓冲**：更新 `outputs[i]`（`ControlWord`、`ModeofOperation`、`TargetPostion` 等），等待下一轮硬件定时器通知唤醒。
- **零阻塞铁律**：上述 5 步及定时器 ISR 内**严禁**出现 `pvPortMalloc`/`vPortFree`、`malloc`/`free`、`vTaskSuspendAll`、`printf`/`EC_PRINT`、Flash/QSPI 读写、阻塞式信号量/互斥锁等待。

### 5.4 CiA 402 CSP 安全使能与防飞车红线
- **使能前强制同步位置**：切入 `CyclicSyncPosition`（`0x6060 = 8`）以及状态机由 `SwitchedOn` 切向 `OperationEnabled` 之前，**必须将 `outputs[slave]->TargetPostion` 与内部轨迹规划器当前位置同步为 `inputs[slave]->PositionActualValue`**，并确认 `inputs[slave]->ModeOfOperationDisplay == CyclicSyncPosition` 后才允许输出轨迹增量，严禁使能瞬间指令位置跳变引发飞车或跟随误差报警。
- **单周期增量限幅与异常保护**：对 CSP 单步位置增量做最大允许步长保护；检测到 `wkc < expectedWKC` 连续超阈值、从站脱离 OP、DC 同步失锁（偏差连续超限）或伺服 Fault（`STATUSWORD_MASK_FAULT` / `ServoExtraState_FollowingError`）时，立即冻结 CSP 位置输出、通知运动规划层停机并进入受控故障态。

### 5.5 STM32H743 内存与 Cache 一致性
- 严禁随意改动 `ctrl_eth.c` 与 `CutterBarConfig.sct` 中 ETH DMA 描述符及 Tx/Rx 缓冲区所在的 Non-Cacheable RAM 分区与 MPU 配置。
- 如调整 `IOmap` 大小或新增跨 DMA/中断共享缓冲，须核实 4 字节/32 字节对齐及 Cortex-M7 D-Cache 一致性。

---

## 6. Agent 标准执行工作流（必须严格分阶段执行）

### 阶段一：只读勘察与方案确认（禁止修改任何文件）
开始编码前，先读取 `Core/Src/tim.c`、`Core/Src/stm32h7xx_it.c`、`Core/Inc/FreeRTOSConfig.h`、`Application/Src/app_motion.c`、`Application/Src/app_init.c`、`Control/Src/ctrl_tim.c`、`Control/Src/ctrl_eth.c`，向用户提交包含以下 4 项内容的方案，**获确认后再动工**：
1. **定时器分配方案**：确认 `htim5`/`htim12` 当前时钟与重载参数，并选定用于 1ms DC 锁相唤醒的硬件定时器及 NVIC 优先级。
2. **PDO 与 SDO 最终映射表**：对照 `Σ-XS伺服驱动器.pdf`（及 SV660N 兼容性）列出精确的 `0x1600`/`0x1A00`/`0x60C2`/`0x1C32` 配置与结构体字节数。
3. **与 `app_motion.c` 的 1ms 周期接口设计**：明确非实时指令/运动规划器如何无锁接入 1ms CSP 目标位置下发。
4. **拟修改/新增文件清单**：逐文件列出改动范围。

### 阶段二：最小化增量编码
- 严格遵循第 3 节原生风格与第 5 节硬约束实施修改；不顺手格式化或重构无关历史代码。

### 阶段三：交付自检清单
每次提交代码后，必须附带以下核对结果：
- [ ] **Keil 工程同步项**：列出所有新增 `.c` 文件及需要更新的头文件路径（如无新增则明确写“无”）。
- [ ] **实时路径核查**：确认 1ms 周期任务与 ISR 内无堆分配、无串口打印、无 `vTaskSuspendAll()`、中断优先级合法。
- [ ] **防飞车核查**：确认切入 CSP 及 `OperationEnabled` 前已执行 `TargetPostion = PositionActualValue` 位置同步。
- [ ] **上板观测建议**：给出需监控的调试变量（`wkc` 丢帧计数、`ec_DCtime` 最大/最小相位偏差、`dc_arr_adjust` 限幅触发次数及 GPIO 翻转实测周期抖动）。   