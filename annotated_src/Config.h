/*
 * 文件：Config.h
 * 功能：集中保存扩展功能开关，用布尔常量控制某些命令是否启用。
 * 系统位置：这是全局配置模块，被 main.cpp 和 BankSystem.cpp 读取，用于决定是否解析或执行扩展功能。
 * 依赖模块：本文件不依赖其他业务类，只定义 Config 命名空间中的常量。
 * C++知识点：命名空间、const 常量、头文件、条件式功能控制。
 */
#pragma once

/*
 * 命名空间 Config：
 * 作用是把功能开关集中放在一起，避免全局变量名字和其他文件冲突。
 * 这里的变量都是 const bool，编译后不会被程序运行时修改。
 * 这里需要特别注意：某个开关为 false 只表示“命令入口默认关闭”，不表示相关代码不存在。
 * 例如安全系统、投资理财、共享账户的类成员和函数都在代码中保留，注释版也必须阅读这些代码。
 * 答辩时可以解释：用开关隔离扩展功能，是为了在保持基础评测稳定的同时，保留后续展示和扩展能力。
 */
namespace Config {
    // ==========================================
    //  功能开关
    //  关闭后可快速还原为基础版本，保证在线评测兼容
    // ==========================================

    // bool 类型：只保存 true/false。生命周期是整个程序运行期间，作用域是 Config 命名空间。
    // 定期存款功能 (v1.2)：main.cpp 只有在它为 true 时才识别 FD_CREATE 等命令。
    const bool ENABLE_FIXED_DEPOSIT = true;

    // 真实信用账户计息 (v1.3)：控制 CREDIT_CONSUME、CREDIT_CASH、CREDIT_REPAY 等命令。
    const bool ENABLE_REAL_CREDIT = true;

    // 安全校验 (v1.4)：当前为 false，所以 LOGIN、LOGOUT、SET_PASSWORD 等安全命令不会执行成功。
    // 但 User 中的 password/failedLoginCount/locked 和 BankSystem 中的 login/logout 等函数仍然存在。
    // 这些代码展示了“密码校验、失败次数统计、锁定、管理员解锁、安全状态持久化”的设计思路。
    const bool ENABLE_SECURITY = false;

    // 投资理财 (v1.5, 默认关闭以保持基础评测兼容)：代码存在，但命令入口默认关闭。
    // 关闭时 CREATE_PRODUCT、BUY_INVESTMENT 等命令会被 main.cpp 判定为未识别/失败。
    // 相关结构 InvestmentProduct 和 InvestmentHolding 仍然说明了产品目录与用户持仓如何分开保存。
    const bool ENABLE_INVESTMENT = false;

    // 共享账户 (v1.6, 默认关闭以保持基础评测兼容)：代码存在，但命令入口默认关闭。
    // 关闭时 SHARE_ACCOUNT、QUERY_SHARED 等命令不会生效。
    // 相关代码仍然展示了“账户授权表 sharedAccountUsers”和“当前用户访问共享账户”的基本设计。
    const bool ENABLE_SHARED_ACCOUNT = false;

    // 调试输出：当前代码没有大量使用该开关，保留给后续调试。
    const bool ENABLE_DEBUG = false;
}
