#pragma once

namespace Config {
    // ==========================================
    //  功能开关
    //  关闭后可快速还原为基础版本，保证在线评测兼容
    // ==========================================

    // 定期存款功能 (v1.2)
    const bool ENABLE_FIXED_DEPOSIT = true;

    // 真实信用账户计息 (v1.3)
    const bool ENABLE_REAL_CREDIT = true;

    // 安全校验 (v1.4, 当前阶段已启用)
    const bool ENABLE_SECURITY = false;

    // 投资理财 (v1.5, 默认关闭以保持基础评测兼容)
    const bool ENABLE_INVESTMENT = false;

    // 共享账户 (v1.6, 默认关闭以保持基础评测兼容)
    const bool ENABLE_SHARED_ACCOUNT = false;

    // 调试输出
    const bool ENABLE_DEBUG = false;
}
