#include "Account.h" // 引入我们刚才写的头文件

// 1. 构造函数的实现
// 这里使用了 C++ 的“初始化列表（Initializer List）”，这是一种更高效且规范的赋值方式
Account::Account(int _id, const std::string& _name, double _balance, const Date& _openDate)
    : id(_id), name(_name), balance(_balance), openDate(_openDate)
{
    // 函数体可以留空，因为变量都在上面的初始化列表中赋好值了
}

// 2. 存款 (deposit) 功能的通用实现
bool Account::deposit(double amount) {
    // 根据大作业文档要求：金额必须为非负数（为0合法，余额不变）。若金额为负数，则操作失败。
    if (amount < 0) {
        return false; // 操作失败，返回 0
    }

    balance += amount; // 余额增加
    return true;       // 操作成功，返回 1
}

// 注意：withdraw、settleInterest 和 query 是纯虚函数（= 0），
// 它们不需要在这个基类的 .cpp 里写实现，而是留给储蓄账户和信用账户去写的！