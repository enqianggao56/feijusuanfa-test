# Σ-XS 单轴 1 ms CSP 调试与验收

## 构建与验证记录

目标是 MDK-ARM/CutterBar.uvprojx 的 CutterBar，STM32H743IITx、Arm Compiler 6。使用 µVision 的 **Rebuild all target files**。烧录前检查本次 AXF 的时间和 MAP，确认 TIM6_DAC_IRQHandler 指向 stm32h7xx_it.o、DMA 数据在 0x30000000 起的 D2 SRAM1/2、两组 DMA 描述符完整位于 0x30040000～0x300403FF。仓库目录中可能存在以前的本机构建产物。

| 验证 | 本次结果 |
|---|---|
| C 交叉编译 | 从 uvprojx 取出全部 78 个 C 源文件，使用 arm-none-eabi-gcc 9.2.1、Cortex-M7、Thumb、FPv5-D16 hard-float、O2 编译通过。|
| GNU 诊断链接 | 78 个对象与从工程向量表派生的临时 GNU 向量、内存脚本链接通过。检查了 TIM6 中断符号、DMA 池和描述符地址。此链接用于检查符号和放置。|
| 模拟从站配置 | 三种合法的 60C2 组合通过。多从站、错误周期、零减速度、SDO 长度错误或 abort 均阻止配置成功。|
| 主机逻辑测试 | 用模拟 PHY、PDO、AL 状态和时钟执行状态机。验证上电不使能、分步预装、连续 100 万次 HOLD、负位移和零位移、序号错误和欠载、使能超时、WKC/TX/相位/模式/驱动故障、Quick Stop、复位脉冲和超期撤权。|
| Keil 原生编译链接、板上 1 ms、连续 100 万周期、驱动停机效果 | **待实测**。本次环境没有 µVision、目标板和伺服。500 µs、200 µs、250 µs 和锁相窗口均为调试初值。|

## 修改清单

| 位置 | 实现 |
|---|---|
| Application/Src/app_ethercat.c、Inc/app_ethercat.h、Inc/def_ethercat.h | 单轴总线所有者、配置读回、小端 PDO、任务命令、静态目标队列、CiA402 状态和诊断。轴 0 固定使用 SOEM 从站 1。|
| Application/Src/app_csp_test.c、Inc/app_csp_test.h | 以当前有效实际位置为起点，逐毫秒取五次多项式的绝对位置。检查终点范围、峰值速度和取整后的逐点增量。|
| Application/Src/app_common.c、Inc/app_common.h、Core/Src/freertos.c、main.c、tim.c、stm32h7xx_it.c 及中断和定时器头文件 | 优先级 6 的唯一 EtherCAT 任务。TIM6 以 1 MHz 计数，名义 ARR=999，中断优先级 5。TIM5/TIM12 为 SOEM 提供微秒/秒。|
| EtherCAT/osal/osal.c、osal.h、oshw/nicdrv.c、soem/ethercatmain.c | 一致性取时、按 TIM12 实际周期扩展回绕。收帧长度和索引检查、失败传播、所有帧共享截止时间。分开读写 PDO 的驱动把 DC 时间戳放在输出帧。|
| EtherCAT/soem/ethercatcoe.c、ethercatconfig.c、ethercatmain.h | 校验 SDO 响应命令及子索引，保留 abort code。已逐项读回的固定映射交给 SOEM 配置 SM/FMMU，再读 ESC 核对 SM2/SM3 字节数。|
| Control/Src/ctrl_eth.c、Inc/ctrl_eth.h、Core/Src/eth.c、MDK-ARM/CutterBarConfig.sct | DP83848 型号与实际链路校验，非阻塞 DMA、对齐静态池和按范围的缓存维护。TX 在确认 OWN 清零的完成回调中回收，RX 完成拷贝后才允许 HAL 重新分配。|
| MDK-ARM/CutterBar.uvprojx | 加入测试模块，移除 SpeedLib 编译组。|

## 周期和命令

RxPDO 为控制字、模式、目标位置，共 7 字节。TxPDO 为状态字、实际位置、实际速度、实际转矩、模式显示，共 13 字节。单轴正常 OP 的期望 WKC 为 3。每个应用 SDO 写入均立即读回，映射激活后再核对条目。605A:00=2、6085:00 非零、10F1:02=9 是启动条件。沿用驱动的原始单位和减速度。

手册第 519～520、573、601 页说明了 Sync0、只读同步类型/周期和插补时间。主站验证 1C32:01=2、1C32:02=1000000，并按 60C2 两个字段的实际组合校验 1 ms。第 574～575 页描述本地同步丢帧计数及 A12h/SAFE-OP 反应。10F1:02 的值 9 是内部计数器限值，不能换算成固定 9 ms 停机时间。[Σ-XS 伺服驱动器手册](../Σ-XS伺服驱动器.pdf)

DP83848 通过 PHYSTS 的链路、速率和双工位确认工作条件。[TI DP83848 数据手册](https://www.ti.com/lit/ds/symlink/dp83848i.pdf)

在 SAFE-OP 开始周期交换，采集参考钟并锁相，随后申请 OP。默认目标帧的 DC 相位为对应 Sync0 前 250 µs。phase_error_ns 为参考钟输出帧采样相对于目标相位的有符号误差，正数表示帧偏晚。任务调整 TIM6 的 ARR，每次最多 ±20 µs。连续 64 个有效周期进入 ±30 µs 窗口后开放使能条件。该相位是从站 DC 参考钟测量值，板上还需对照实际 Sync0 边沿。

在 Keil Watch 以运行中写入的方式操作 csp_command，等待命令被消费后再写下一条。枚举值见下表。测试位移和持续时间在触发前设置。应用代码也可调用 csp_request_test(delta_raw, duration_ms)，返回 1 表示请求已收下，当周期的范围和状态校验结果见 csp.state、csp.fault。

| 命令值 | 动作 |
|---|---|
| 1 CMD_ENABLE | 从 IDLE 且 Switch On Disabled 开始，发送 6060=8，等待 6061=8，预装 607A，再按 6、7、15 使能。|
| 2 CMD_STOP | 清除点队列，持续发送 Quick Stop 控制字 0x0002，等待驱动减速并回到 Switch On Disabled。|
| 3 CMD_RESET | 故障后显式复位。若连接已丢失，先重建总线。重建后仍保留故障锁存，需要在稳定 OP 下再复位一次。|
| 4 CMD_STREAM | 在 HOLD 进入 STREAM，在本次释放消费第一个点。|
| 5 CMD_HOLD | 结束 STREAM 或测试，清除待用点，保持最后目标位置。|
| 6 CMD_TEST | 在 HOLD 显式触发测试，使用 csp_test_delta_raw 和 csp_test_duration_ms，完成后进入 HOLD。|

流接口 csp_submit_target(0, point) 以值复制写入 32 点静态队列，返回 0 表示未入队。生产者可在 HOLD 预填。第一个点的 cycle_seq 等于消费 CMD_STREAM 的周期号，后续按无符号 32 位逐周期递增。开始时，任务调用方可在短临界区内按 csp_release_seq + 1 提交首点并发布命令。结束时在下一次取点前发布 CMD_HOLD。序号不匹配、欠载或相邻目标跳变超过 CSP_MAX_STEP_RAW 均锁存故障。初始每周期上限为 100 个原始单位。该值和测试位移需按实际机构核准。上电位移、测试触发均为零。

## Keil 观察变量

| 观察项 | 用途 |
|---|---|
| csp.cycle_seq、op_cycles、op_good_run | TIM6 释放号、OP 交换次数、连续有效且同步稳定的 OP 周期数。以下省略的字段均属于 csp。|
| max_release_latency_us、max_jitter_us、max_exec_us、max_response_us、max_rx_us | 最大唤醒延迟、任务两次开始间隔偏离 1000 µs 的最大绝对值（包含相位调整）、任务执行耗时、从释放至检查点的总耗时、PDO 接收调用最大耗时。|
| missed_cycles、overruns、tx_errors、rx_errors、wkc_errors | 通知跨过的周期数、截止/释放异常、发送失败、接收错误或无回帧、OP 的 WKC 异常次数。|
| wkc、expected_wkc、link_ok、op、al_state、al_status_code | 实际/期望 WKC、100M 全双工、已确认 OP 及 AL 状态/状态码。|
| lock_count、phase_error_ns、max_phase_error_ns、max_op_phase_error_ns、correction_us、sync_losses | 锁相计数、当前/全程最大/OP 最大相差、当前释放修正、失锁次数。全程最大值含初次捕获。|
| state、fault、motion_permitted、controlword、statusword、mode_display、target_raw、actual_raw、velocity_raw、torque_raw | 执行状态、首次故障原因、运动许可和 PDO 内容。|
| sdo_index、sdo_sub、sdo_wkc、sdo_size、sdo_value、sdo_error_type、sdo_error_code、quick_stop_decel | 配置中止时的对象、WKC、长度、值、SOEM 错误和驱动返回码，以及读回的现用 Quick Stop 减速度。|
| ec_slave[1].Obytes、ec_slave[1].Ibytes、ec_DCtime | 进程映像核对和参考钟。读取 64 位值时用一致快照。|

## 实机验收顺序

1. **当前位置保持。** 在设备允许的调试工况下确认机械行程、原始单位及独立停止手段。仅接这一台 Σ-XS，启动后确认 link_ok=1、op=1、lock_count=64、wkc=expected_wkc=3、字节数 7/13、state=CSP_IDLE。记录当前 6064 和现有 6085。发布 CMD_ENABLE，跟踪 6061=8、预装位置以及状态字低位 0x21→0x23→0x27。进入 CSP_HOLD 后目标保持在使能前采集的位置，记录实际位置偏差。
2. **低速小位移。** 先以 delta_raw=0 和非零 duration_ms 触发一次。确认零位移后，按机构允许值填入小的正或负原始位移和足够长的持续时间，再发 CMD_TEST。记录起点、逐点增量和终点。最终目标应为触发时实际位置加 delta_raw，随后持续 HOLD。
3. **停止。** 在批准的小位移动作中发送 CMD_STOP，记录 6040、6041、速度及实际停止距离。确认 605A=2 对应的停止过程、最终 Switch On Disabled、运动许可撤销和后续周期交换。再次使能应从新采集的实际位置开始。
4. **断线恢复。** 在可控的测试条件下断开 EtherCAT，独立读取驱动侧事件、驱动本地停止反应、实际速度及停止距离，同时记录主站链路、故障和许可。另用可控丢帧条件验证 Sync0 仍运行而 SM2 输出未更新时本地 10F1 保护及 A12h/SAFE-OP。物理断链与单独丢帧分别记录。重新接线后检查旧目标已取消。必要时发 CMD_RESET 重建 PRE-OP→SAFE-OP→OP。链路、WKC 和 DC 稳定后显式复位驱动，回到 IDLE 并重新采集 6064，再单独发送 CMD_ENABLE。
5. **连续周期验收。** 从稳定 OP 开始另取一次无故障窗口，保存所有计数器的基线和终值。运行至少 1,000,000 个连续周期（名义 16 分 40 秒），确认 op_good_run 的增量、wkc=3、无漏周期、超期、收发错误、WKC 异常或失锁。记录相位和响应峰值，并用总线采集配合 Sync0 信号复核目标到达提前量、PDO 接收 200 µs 和释放至完成 500 µs 预算。不要用暂停内核的断点测周期。分开保存故障注入数据与正常运行数据。

现场记录应包含固件提交、驱动型号/版本、实际接线、负载和调试器采样方式。当前连续周期时限、WKC、相位、停止距离和断线保护的**实机结果均为未实测**。
