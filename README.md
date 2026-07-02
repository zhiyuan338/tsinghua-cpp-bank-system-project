# 银行管理系统（Bank System）

> 清华大学 2025–2026 春季学期《计算机程序设计基础》（郑莉老师）课程大作业
>
> 一个基于 C++ 的命令行银行管理系统。在教材第八章银行账户综合实例的基础上扩展，综合运用**类与对象、继承与多态、数据共享与保护、数组、指针、字符串、文件输入输出**等课程知识。

本项目已通过课程在线评测全部基础测例，并实现定期存款、真实信用账户计息、安全校验、投资理财、共享账户等多项扩展功能。

---

## 目录

- [一、项目简介](#一项目简介)
- [二、功能特性](#二功能特性)
- [三、目录结构](#三目录结构)
- [四、快速开始](#四快速开始)
- [五、如何使用（命令一览）](#五如何使用命令一览)
- [六、如何阅读代码](#六如何阅读代码)
- [七、如何参考设计](#七如何参考设计)
- [八、如何运行测试](#八如何运行测试)
- [九、功能开关（Config.h）](#九功能开关configh)
- [十、版本与标签](#十版本与标签)

---

## 一、项目简介

系统启动时自动创建管理员用户 `admin` 和默认用户 `default`，系统日期初始化为 `1970-01-01`。用户通过命令行输入指令完成银行业务操作。

核心设计思想：

- **面向对象**：以 `Account` 为抽象基类，`SavingsAccount` / `CreditAccount` 继承实现，通过多态处理不同账户规则。
- **模块化解耦**：账户、用户、日期、日志、文件管理各自独立，由 `BankSystem` 统一调度。
- **可追溯 / 可恢复**：所有改变状态的命令写入日志，支持 `ROLLBACK` 回滚与 `SAVE` / `RESUME` 文件持久化。
- **配置驱动**：扩展功能通过 `Config.h` 的功能开关控制，可一键在「基础评测版本」与「答辩展示版本」之间切换。

---

## 二、功能特性

### 基础功能（已通过在线评测）

| 分类 | 命令 |
| --- | --- |
| 账户管理 | `OPEN` `CLOSE` `MODIFY NAME` `MODIFY CREDIT` `QUERY` `QUERYALL` |
| 资金交易 | `DEPOSIT` `WITHDRAW` `TRANSFER` |
| 日期与利息 | `SHOW_DATE` `ADD_DAY` `SET_DATE`（日期推进自动触发计息） |
| 日志与回滚 | `LOG` `ROLLBACK` |
| 文件持久化 | `SAVE` `RESUME` |
| 多用户管理 | `CREATE_USER` `DELETE_USER` `QUERY_USER` `QUERY_USERLIST` `SWITCH` `WHOAMI` |

### 扩展功能

| 模块 | 命令 | 默认开关 |
| --- | --- | --- |
| 定期存款 | `FD_CREATE` `FD_QUERY` `FD_WITHDRAW`（支持部分支取） | 启用 |
| 真实信用账户计息 | `CREDIT_CONSUME` `CREDIT_CASH` `CREDIT_REPAY` `CREDIT_BILL` `SET_REPAY_DAY` | 启用 |
| 安全校验 | `LOGIN` `LOGOUT` `WHOLOGIN` `SET_PASSWORD` `UNLOCK_USER` | 可配置 |
| 投资理财 | `CREATE_PRODUCT` `DELETE_PRODUCT` `BUY_INVESTMENT` `REDEEM_INVESTMENT` `QUERY_INVESTMENT` | 可配置 |
| 共享账户 | `SHARE_ACCOUNT` `UNSHARE_ACCOUNT` `QUERY_SHARED` `QUERY_SHARE_USERS` | 可配置 |

> 利率默认值见 `src/Constants.h`：储蓄 1.15%、信用 2.25%、透支日利率 0.05%、定期 1.80%。

---

## 三、目录结构

```
bank-system-project/
│
├── README.md                  # 本文件
├── AGENTS.md                  # AI 协作开发流程说明（开发规范与决策记录）
├── .gitignore
│
├── src/                       # 源代码（编译用，19 个 .h/.cpp 文件）
├── annotated_src/             # 源代码的「中文注释教学版」副本，附带阅读指南
│   └── 如何阅读这份注释版代码.md
│
├── docs/                      # 全部设计文档与说明
│   ├── 项目说明书.md            #   完整设计说明书（功能/类图/类设计/算法）
│   ├── 手动测试说明.md          #   手动测试命令清单与预期现象
│   ├── 代码逐块讲解与答辩复习.md #   逐文件、逐函数讲解
│   ├── 答辩前最后复习重点.md     #   答辩要点速览
│   ├── 测试用例说明.md          #   test/expected/result 说明
│   └── 大作业说明文档.pdf       #   课程原始作业要求
│
├── scripts/                   # 自动化脚本
│   ├── run_tests.ps1           #   自动测试运行器（比对 test/ 与 expected/）
│   └── demo_test.ps1           #   交互式演示脚本（适合答辩）
│
├── test/                      # 测试输入文件（*.txt 为自动测试用例，*.in 为早期格式）
├── expected/                  # 参考答案（*.out 对应 *.txt）
├── result/                    # 自动测试输出（运行产物，已 gitignore，不入库）
│
└── bank-system-project/       # Visual Studio 工程文件（.vcxproj 等）
```

> **关于两套源码**：`src/` 是实际编译的干净源码；`annotated_src/` 是同样代码加上详尽中文注释的「教学版」，仅用于阅读理解，不参与编译。两者类名、函数签名、输入输出格式完全一致。

---

## 四、快速开始

### 4.1 编译

推荐使用 **Visual Studio 2022**：

1. 打开 `bank-system-project\bank-system-project.vcxproj`（或 `.slnx`）。
2. 选择 **x64** 平台、**Debug** 配置。
3. 生成解决方案。
4. 编译产物：`bank-system-project\x64\Debug\bank-system-project.exe`。

> 也可用 VSCode + MSVC 工具链，只要保证最终可执行文件位于上述路径（否则需用环境变量 `BANK_EXE` 指定，见第八节）。

### 4.2 运行

```powershell
.\bank-system-project\x64\Debug\bank-system-project.exe
```

程序启动后逐行输入命令，每条命令回车后立即输出结果：

- 成功的状态变更命令 → 输出 `1`
- 失败的命令 → 输出 `0`
- 查询类命令 → 直接输出账户 / 日期 / 日志等信息，失败则输出 `0`

最小示例：

```text
WHOAMI
OPEN 1 S alice 1000
QUERY 1
DEPOSIT 1 500
WITHDRAW 1 200
QUERY 1
```

预期输出：

```text
default
1
1 S alice 1000.00
1
1
1 S alice 1300.00
```

---

## 五、如何使用（命令一览）

> 完整命令格式与预期现象见 [`docs/手动测试说明.md`](docs/手动测试说明.md)。

### 5.1 账户与交易

```text
OPEN  <id> S <name> <amount>          # 开储蓄账户
OPEN  <id> C <name> <creditLimit>     # 开信用账户
CLOSE <id>
MODIFY NAME   <id> <newName>
MODIFY CREDIT <id> <newLimit>
QUERY    <id>
QUERYALL

DEPOSIT  <id> <amount>
WITHDRAW <id> <amount>
TRANSFER <srcId> <tgtId> <amount>
```

### 5.2 日期、日志、存档

```text
SHOW_DATE
ADD_DAY   <days>
SET_DATE  <year> <month> <day>

LOG
ROLLBACK  <logId>          # 0 表示清空，需管理员

SAVE    <filename>         # 需管理员
RESUME  <filename>         # 仅初始状态可用，需管理员
```

### 5.3 多用户

```text
CREATE_USER   <username>   # 需当前用户为 admin
DELETE_USER   <username>
QUERY_USER    <username>
QUERY_USERLIST
SWITCH  <username>
WHOAMI
```

### 5.4 扩展功能

```text
# 定期存款
FD_CREATE  <id> <amount> <termDays>
FD_QUERY   <id>
FD_WITHDRAW <id> <fdId> <amount>

# 真实信用账户
CREDIT_CONSUME <id> <amount>
CREDIT_CASH    <id> <amount>
CREDIT_REPAY   <id> <amount>
CREDIT_BILL    <id>
SET_REPAY_DAY  <id> <day>

# 安全校验（需 ENABLE_SECURITY）
LOGIN        <username> <password>
LOGOUT
WHOLOGIN
SET_PASSWORD <oldPassword> <newPassword>
UNLOCK_USER  <username>

# 投资理财（需 ENABLE_INVESTMENT）
CREATE_PRODUCT     <name> <annualRate> <termDays>
DELETE_PRODUCT     <name>
BUY_INVESTMENT     <id> <productName> <amount>
REDEEM_INVESTMENT  <id> <productName> <amount>
QUERY_INVESTMENT   <id>

# 共享账户（需 ENABLE_SHARED_ACCOUNT）
SHARE_ACCOUNT    <id> <username>
UNSHARE_ACCOUNT  <id> <username>
QUERY_SHARED
QUERY_SHARE_USERS <id>
```

> **管理员命令提示**：开启安全校验后，`ROLLBACK` / `SAVE` / `RESUME` 需先 `LOGIN admin 123456`；`CREATE_USER` / `DELETE_USER` / `QUERY_USERLIST` 还需 `SWITCH admin`。

---

## 六、如何阅读代码

推荐阅读顺序（先理解全局，再深入细节）：

1. **[`docs/代码逐块讲解与答辩复习.md`](docs/代码逐块讲解与答辩复习.md)** —— 先读这篇，建立全局视图。
2. **`src/main.cpp`** —— 程序入口、命令解析（`executeCommand`）、`LOG/SAVE/RESUME/ROLLBACK` 的特殊处理。理解「一条命令的完整执行流程」。
3. **`src/BankSystem.h` / `.cpp`** —— 系统核心业务层，所有命令最终都调度到这里。
4. **`src/Account.h` / `.cpp`** —— 抽象基类，理解为什么 `withdraw` / `settleInterest` / `query` 是虚函数。
5. **`src/SavingsAccount.*` / `src/CreditAccount.*`** —— 派生类，看多态如何落地。
6. **`src/User.*`** —— 用户如何用 `map<int, Account*>` 持有账户，析构为何要 `delete`。
7. **`src/CommandLog.*` / `src/FileManager.*`** —— 日志与文件持久化的实现。
8. **`src/Date.*` / `src/Constants.h` / `src/Config.h`** —— 工具与配置。

如果想看**带详尽中文注释**的版本，直接读 [`annotated_src/`](annotated_src/)，并先看其中的 [`如何阅读这份注释版代码.md`](annotated_src/如何阅读这份注释版代码.md)。

### 一条命令的执行流程（以 `TRANSFER 1 2 50` 为例）

```
getline 读取整行 → main.cpp 用 stringstream 拆出命令名与参数
   → executeCommand 调用 BankSystem::transfer(1,2,50)
   → 在当前用户(或共享授权)中找源账户，全局找目标账户
   → srcAcc->withdraw(50) 成功后 tgtAcc->deposit(50)   ← 多态发生处
   → 成功输出 1 / 失败输出 0；成功且改变状态则写入 CommandLog
```

---

## 七、如何参考设计

### 7.1 核心设计文档

- **[`docs/项目说明书.md`](docs/项目说明书.md)**：最完整的设计说明书，包含：
  - 系统功能概述与特点
  - **完整 UML 类图**（Mermaid 格式，可直接渲染）
  - 每个类 / 结构体的职责、数据成员、成员函数说明
  - 主要技术难点与算法设计（账户多态、日期推进与利息、浮点精度、日志回滚、文件持久化、功能开关）
- **[`docs/答辩前最后复习重点.md`](docs/答辩前最后复习重点.md)**：答辩要点速览。

### 7.2 类结构概览

```
Account (抽象基类)
 ├── SavingsAccount          ── 内含 FixedDeposit[]（定期存款）
 └── CreditAccount           ── 内含 DebtRecord[]（信用债务）

User  ── 持有 map<int,Account*> 和 InvestmentHolding[]（理财持仓）
BankSystem ── 聚合所有 User、当前日期、理财产品目录、共享授权表
Date / CommandLog / FileManager ── 工具与基础设施
Constants / Config ── 命名空间形式的常量与功能开关
```

### 7.3 关键设计点（适合写入自己的设计说明书）

1. **继承与多态**：`Account*` 统一管理两类账户，`withdraw/settleInterest/query` 为虚函数。
2. **日志重放式回滚**：`ROLLBACK n` 取前 n 条日志重放，实现状态可追溯。
3. **文件持久化**：`SAVE` 把日志序列写文件，`RESUME` 在初始状态下重放恢复。
4. **浮点精度控制**：用 `Constants::EPS` 做比较，`OUTPUT_ZERO_THRESHOLD` 处理输出。
5. **功能开关（Feature Toggle）**：`Config.h` 一处开关控制所有扩展命令是否生效，兼顾评测兼容与答辩展示。

---

## 八、如何运行测试

### 8.1 自动测试（推荐）

在**项目根目录**执行：

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\run_tests.ps1
```

脚本会根据 `src/Config.h` 自动选择对应测试集，运行 `test/*.txt`，把输出写入 `result/*.out`，并与 `expected/*.out` 逐行比对，输出 PASS / FAIL 统计。

可执行文件不在默认路径时：

```powershell
$env:BANK_EXE = "你的\路径\bank-system-project.exe"
powershell -ExecutionPolicy Bypass -File .\scripts\run_tests.ps1
```

### 8.2 交互式演示（适合答辩）

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\demo_test.ps1
```

该脚本会按模块逐条输入命令并打印输出与预期，自动探测已启用的扩展功能，未启用模块自动 SKIP。

### 8.3 测试文件说明

完整的测试文件命名规则、分组、`.in`/`.expected` 历史格式说明，见 [`docs/测试用例说明.md`](docs/测试用例说明.md)。

---

## 九、功能开关（Config.h）

`src/Config.h` 集中管理扩展功能开关：

```cpp
ENABLE_FIXED_DEPOSIT  = true    // 定期存款
ENABLE_REAL_CREDIT    = true    // 真实信用账户计息
ENABLE_SECURITY       = ...     // 安全校验
ENABLE_INVESTMENT     = ...     // 投资理财
ENABLE_SHARED_ACCOUNT = ...     // 共享账户
ENABLE_DEBUG          = false   // 调试输出
```

- **基础评测**：关闭 `SECURITY` / `INVESTMENT` / `SHARED_ACCOUNT`，系统与原始在线评测完全兼容。
- **答辩展示**：全部开启，演示完整业务。开关切换后需重新编译。

> 当前仓库提交状态可在 `src/Config.h` 顶部查看。

---

## 十、版本与标签

本项目采用语义化标签标记里程碑：

| 标签 | 含义 |
| --- | --- |
| `v1.0-basic-pass` | 基础功能通过在线评测 |
| `v1.1-constants` | 统一常量到 `Constants.h` |
| `v1.2-fixed-deposit` | 定期存款功能 |
| `v1.3-credit-interest` | 真实信用账户计息 |
| `v1.4-security` | 安全校验 |
| `v1.5-investment` | 投资理财 |
| `v1.6-shared-account` | 共享账户 |
| `v2.0-final` / `v2.1` | 功能完成里程碑 |
| `v2.2-pre-cleanup` | 整理前的存档点 |
| `v2.3-cleanup` | 目录整理 + README 收尾 |

---

## 许可

本项目采用 [知识共享署名 4.0 国际许可协议（CC BY 4.0）](https://creativecommons.org/licenses/by/4.0/) 进行许可。

你可以自由分享（复制、转发）与改编（修改、再创作），包括用于商业目的，前提是：

- **署名**：注明原作者 zhiyuan338，并附上本协议链接。详见 [`LICENSE`](LICENSE)。

> 本项目为课程作业，欢迎作为学习参考。但如参考本仓库完成自己的课程作业，请务必遵守所在课程的学术诚信要求，独立完成。
