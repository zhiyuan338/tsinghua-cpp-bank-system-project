/*
 * 文件：Account.cpp
 * 功能：实现 Account 基类中所有账户通用的构造逻辑和存款逻辑。
 * 系统位置：账户体系的公共实现文件，SavingsAccount 和 CreditAccount 都复用这里的 deposit。
 * 依赖模块：依赖 Account.h；Account.h 又依赖 Date.h。
 * C++知识点：构造函数定义、初始化列表、成员函数定义、函数复用、返回 bool 表示成功失败。
 */
#include "Account.h" // 引入我们刚才写的头文件

/*
 * 函数：Account::Account
 * 作用：构造一个账户基类部分，初始化 ID、账户名、余额和开户日期。
 * 参数：_id 是账户编号；_name 是账户名；_balance 是初始余额；_openDate 是开户日期。
 * 返回值：构造函数没有返回值。
 * 状态修改：创建对象时初始化成员变量。
 * 调用关系：SavingsAccount 和 CreditAccount 构造函数都会先调用它。
 * 答辩解释：初始化列表能直接构造成员变量，比在函数体里再赋值更规范。
 */
// 1. 构造函数的实现
// 这里使用了 C++ 的“初始化列表（Initializer List）”，这是一种更高效且规范的赋值方式
Account::Account(int _id, const std::string& _name, double _balance, const Date& _openDate)
    : id(_id), name(_name), balance(_balance), openDate(_openDate)
{
    // 函数体可以留空，因为变量都在上面的初始化列表中赋好值了
}

/*
 * 函数：Account::deposit
 * 作用：实现所有账户都通用的存款操作。
 * 参数：amount 表示存款金额。
 * 返回值：金额合法则返回 true，金额为负则返回 false。
 * 状态修改：成功时修改 balance。
 * 调用关系：BankSystem::deposit 会调用它；CreditAccount::repay 也会调用它增加余额。
 * 失败条件：amount < 0。
 * 答辩解释：存款规则对储蓄和信用账户相同，所以放在父类，体现函数复用。
 */
// 2. 存款 (deposit) 功能的通用实现
bool Account::deposit(double amount) {
    // 输入检查：根据大作业文档要求，金额必须为非负数；0 合法但不会改变余额。
    // 如果不检查负数，用户可以通过“负数存款”变相取钱，破坏业务规则。
    if (amount < 0) {
        return false; // 操作失败，返回 0
    }

    // 状态修改：余额增加。balance 是 protected 成员，只能由账户类及其派生类内部修改。
    balance += amount; // 余额增加
    return true;       // 操作成功，返回 1
}

// 注意：withdraw、settleInterest 和 query 是纯虚函数（= 0），
// 它们不需要在这个基类的 .cpp 里写实现，而是留给储蓄账户和信用账户去写的！
