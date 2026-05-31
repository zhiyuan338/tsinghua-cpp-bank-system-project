# AGENTS.md

## 项目说明

本项目为《程序设计基础》课程大作业。

项目主题：

银行管理系统（Bank System）。

当前状态：

* 基础功能已经全部完成。
* 已通过在线评测全部基础功能测试。
* 当前基础功能版本视为稳定基线。
* 当前开发内容为扩展功能与答辩展示功能。

---

## 当前阶段

当前阶段：

```text
advanced-features
```

当前主要任务：

```text
整理 Constants.h
实现定期存款功能
```

当前稳定版本：

```text
v1.0-basic-pass
```

---

## AI 工作要求

每次修改代码前必须：

### 第一步

阅读本文件（AGENTS.md）。

### 第二步

阅读相关：

```text
.h
.cpp
```

文件。

理解：

* 当前类结构
* 当前数据结构
* 当前命令系统
* 当前日志系统
* 当前回滚机制
* 当前 SAVE / RESUME 机制

### 第三步

分析修改影响范围。

### 第四步

采用最小修改方案。

原则：

```text
优先增加代码
其次局部修改
尽量不删除旧代码
```

---

## 修改完成后的要求

每次代码修改完成后，必须输出：

### 修改报告

格式：

```text
【本次实现功能】

【修改文件列表】

【每个文件修改内容】

【是否影响基础功能】

【是否影响日志系统】

【是否影响SAVE/RESUME】

【是否建议提交Git】
```

---

## AI 测试指导要求

每次完成代码修改后，必须提供测试指导。

### 1. 测试目标

说明：

```text
本次需要验证什么功能
```

例如：

```text
验证定期存款创建
验证提前支取
验证利息结算
```

---

### 2. 测试步骤

必须给出可以直接输入的命令。

例如：

```text
OPEN 1001 S test 10000

FD_CREATE 1001 5000 365

QUERY 1001
```

---

### 3. 预期结果

必须说明：

```text
应该输出什么
状态如何变化
```

例如：

```text
返回1

活期余额：
5000

定期余额：
5000
```

---

### 4. 边界测试

必须至少给出一个错误测试案例。

例如：

```text
FD_CREATE 1001 20000 365
```

预期：

```text
返回0
余额不变
```

---

### 5. 回归测试

如果修改涉及已有模块，必须说明：

```text
建议重新测试哪些基础命令
```

例如：

```text
DEPOSIT
WITHDRAW
TRANSFER
QUERY
SAVE
RESUME
```

---

### 6. Git建议

测试通过后必须说明：

```text
是否建议提交commit
是否建议创建tag
```

例如：

```bash
git commit -m "add fixed deposit feature"

git tag v1.2-fixed-deposit
```
## 自动构建与自动测试要求

当前固定工作流：

```text
AI修改代码
↓
AI生成测试用例
↓
Visual Studio 编译
↓
自动测试
↓
测试通过
↓
Git提交
```

禁止在测试通过前建议用户提交 Git。

---

## Visual Studio 构建环境

当前 Visual Studio 生成的可执行文件路径为：

```text
C:\KamisatoRingo\Designs\bank-system-project\bank-system-project\x64\Debug\bank-system-project.exe
```

AI 在生成测试方案时，应默认使用该可执行文件路径。

---

## 自动测试目录约定

项目根目录下建议建立：

```text
test/
result/
```

其中：

```text
test/
```

用于存放输入测试文件，例如：

```text
basic.txt
fixed_deposit.txt
rollback.txt
save_resume.txt
```

```text
result/
```

用于存放测试输出结果，例如：

```text
basic.out
fixed_deposit.out
rollback.out
save_resume.out
```

---

## 一条指令自动测试

AI 每次生成测试用例后，必须给出一条可直接复制执行的 PowerShell 测试命令。

固定格式：

```powershell
& "C:\KamisatoRingo\Designs\bank-system-project\bank-system-project\x64\Debug\bank-system-project.exe" < ".\test\fixed_deposit.txt" > ".\result\fixed_deposit.out"
```

如果有多个测试文件，应给出连续命令，例如：

```powershell
& "C:\KamisatoRingo\Designs\bank-system-project\bank-system-project\x64\Debug\bank-system-project.exe" < ".\test\basic.txt" > ".\result\basic.out"
& "C:\KamisatoRingo\Designs\bank-system-project\bank-system-project\x64\Debug\bank-system-project.exe" < ".\test\fixed_deposit.txt" > ".\result\fixed_deposit.out"
& "C:\KamisatoRingo\Designs\bank-system-project\bank-system-project\x64\Debug\bank-system-project.exe" < ".\test\rollback.txt" > ".\result\rollback.out"
& "C:\KamisatoRingo\Designs\bank-system-project\bank-system-project\x64\Debug\bank-system-project.exe" < ".\test\save_resume.txt" > ".\result\save_resume.out"
```

---

## 一条指令自动构建并测试

如果用户要求“一条指令完成构建和测试”，AI 应优先给出 PowerShell 脚本方案。

建议脚本文件：

```text
run_tests.ps1
```

该脚本应完成：

```text
1. 调用 Visual Studio / MSBuild 编译项目
2. 检查 exe 是否生成
3. 创建 result 目录
4. 依次运行 test 目录下的测试文件
5. 将输出保存到 result 目录
6. 输出每个测试是否完成
```

用户执行方式：

```powershell
powershell -ExecutionPolicy Bypass -File .\run_tests.ps1
```

测试全部完成后，用户再检查 result 中的输出结果。

---

## Git 提交原则补充

AI 只能在以下条件满足后建议 Git 提交：

```text
1. Visual Studio 编译成功
2. 自动测试已运行
3. 用户确认测试结果正确
```

在此之前，只能建议：

```text
继续修改
继续编译
继续测试
```

不能建议：

```text
git commit
git tag
```

---

## 用户学习优先原则

本项目同时用于学习《程序设计基础》。

AI除了修改代码，还应帮助用户理解代码。

新增内容时应解释：

### 为什么这样设计

例如：

```text
为什么增加结构体
为什么增加成员变量
```

### 数据如何存储

例如：

```text
数据存在哪个类中
为什么放在这里
```

### 功能如何实现

例如：

```text
利息如何计算
日志如何记录
```

### 与现有系统如何协作

例如：

```text
如何与Account协作
如何与User协作
如何与BankSystem协作
```

说明应符合课程学习阶段。

避免使用过度复杂的软件工程术语。

---

## 目录结构要求

所有源码统一放在：

```text
/ src
```

项目结构：

```text
project/
│
├── AGENTS.md
│
└── src/
    ├── *.h
    └── *.cpp
```

禁止擅自修改整体目录结构。

除非用户明确要求，否则不要：

* 创建 include
* 创建 lib
* 创建 build
* 创建 cmake
* 创建复杂工程结构

---

## 课程要求

仅使用课程范围内内容：

* 函数
* 类与对象
* 数据共享与保护
* 数组
* 指针
* 字符串
* 继承
* 多态
* 文件输入输出

优先使用课程知识完成项目。

---

## 禁止事项

除非用户明确要求，否则不要主动引入：

* STL高级算法
* 智能指针
* lambda表达式
* 模板元编程
* 多线程
* 协程
* 网络编程
* 数据库
* GUI
* 第三方库

不要为了展示技术而引入课程之外的大量高级特性。

---

## 基础功能保护原则

基础功能已经通过在线评测。

修改代码时必须保证：

* 原有命令格式不变
* 原有输出格式不变
* 原有逻辑不变

不要主动修改：

```text
OPEN
CLOSE
MODIFY
QUERY
QUERYALL

DEPOSIT
WITHDRAW
TRANSFER

SHOW_DATE
ADD_DAY
SET_DATE

LOG
ROLLBACK

SAVE
RESUME

CREATE_USER
DELETE_USER
QUERY_USER
QUERY_USERLIST

SWITCH
WHOAMI
```

除非用户明确要求。

---

## 扩展功能开发原则

扩展功能优先采用：

* 新增成员变量
* 新增成员函数
* 新增辅助结构体
* 新增命令

优先保证：

```text
1. 不破坏基础功能
2. 不影响在线评测
3. 易于答辩展示
4. 易于写设计说明书
```

---

## 必须完成的扩展功能

### 一、定期存款功能

实现位置：

```text
SavingsAccount
```

要求：

* 支持定期存款
* 支持提前支取
* 到期按定期利率计息
* 提前支取按活期利率计息
* 定期利息与活期利息分开管理

不新增账户类型。

---

### 二、真实信用账户计息

实现位置：

```text
CreditAccount
```

要求：

* 区分消费
* 区分取现
* 消费支持免息期
* 逾期后按日计息
* 取现次日起计息
* 记录每笔透支信息

---

## 可选扩展功能

完成上述功能后：

### 三、安全校验

优先级最高。

包括：

* 密码
* 登录验证
* 错误次数统计
* 锁定机制

---

### 四、投资理财

包括：

* 理财产品
* 购买
* 赎回
* 收益计算

挂在：

```text
User
```

下面管理。

---

### 五、共享账户

最后实现。

原因：

```text
影响权限系统
影响查询系统
影响转账系统
影响销户系统
```

风险最高。

---

## Constants.h

允许建立：

```cpp
Constants.h
```

统一管理：

* 储蓄利率
* 信用利率
* 定期存款利率
* EPS
* 默认参数

避免魔法数字。

---

## Git规范

推荐：

```text
Commit（频繁）
Tag（里程碑）
Branch（阶段）
```

当前：

```text
v1.0-basic-pass
```

后续：

```text
v1.1-constants

v1.2-fixed-deposit

v1.3-credit-interest

v1.4-security

v1.5-investment

v1.6-shared-account

v2.0-defense-ready
```

---

## 项目目标

本项目目标：

* 满足课程要求
* 保持基础功能正确
* 完成扩展功能
* 获得较好的答辩效果
* 保持代码清晰易理解
* 方便设计说明书编写
* 方便答辩展示

所有设计决策均优先服务于以上目标。
