/*
 * 文件：Date.h
 * 功能：声明 Date 日期类，保存年月日，并提供日期比较、日期推进、间隔计算和格式化输出接口。
 * 系统位置：Date 是基础工具类，账户开户日期、当前系统日期、定期到期日、信用账单日期都依赖它。
 * 依赖模块：依赖 <iostream>，具体输出逻辑在 Date.cpp 中实现。
 * C++知识点：class、private 数据保护、构造函数、const 成员函数、运算符重载、对象作为参数传递。
 */
#ifndef DATE_H
#define DATE_H

#include <iostream>

/*
 * 类 Date：
 * 现实对象：银行系统中的一个日期，例如 1970 年 1 月 1 日。
 * 为什么需要：利息计算、定期到期、信用免息期、SAVE/ROLLBACK 后重放日期都需要准确日期。
 * 关系：BankSystem 持有 currentDate；Account 持有 openDate；FixedDeposit、DebtRecord 等结构体也保存 Date 对象。
 * 知识点：封装年月日，避免外部直接把 month 改成 13；const 函数保证查询日期时不修改对象。
 */
class Date
{
private:
    // int 类型：保存年份。private 表示外部不能直接修改，生命周期跟随 Date 对象。
    int year;   // 年
    // int 类型：保存月份。private 保护它不被外部改成非法月份。
    int month;  // 月
    // int 类型：保存日期。private 保护它不被外部改成非法日期。
    int day;    // 日

public:
    // --- 补充的 Getter 接口（开几个查看窗口） ---
    // getter 是封装思想：外部可以读取年月日，但不能直接修改 private 成员。
    int getYear() const { return year; }
    int getMonth() const { return month; }
    int getDay() const { return day; }

    // --- 补充的功能接口 ---
    /*
     * 函数声明：重载小于号。
     * 参数：other 是另一个日期对象，用 const 引用避免复制并保证不修改它。
     * 返回值：当前日期是否早于 other。
     * 状态修改：不修改对象，所以是 const 成员函数。
     * 答辩解释：这样可以自然写 currentDate < newDate，日期比较逻辑集中在 Date 类里。
     */
    bool operator<(const Date& other) const;

    /*
     * 函数声明：获取当前年份天数。
     * 返回值：平年 365，闰年 366。
     * 用途：账户按日计息时，不同年份日利率分母不同。
     */
    int getDaysInCurrentYear() const;

    /*
     * 构造函数声明。
     * 参数：y、m、d 分别表示年、月、日。
     * 作用：创建 Date 对象时完成合法性检查。
     */
    Date(int y, int m, int d);

    /*
     * 函数声明：增加或减少天数。
     * 参数：days 可以为正也可以为负，但 BankSystem 的 ADD_DAY 命令只允许正数。
     * 状态修改：会修改 year/month/day。
     */
    void addDays(int days);

    /*
     * 函数声明：计算两个日期间隔天数。
     * 参数：other 是另一个日期。
     * 返回值：两个日期之间相差的绝对天数。
     */
    int getDistance(const Date& other) const;

    /*
     * 函数声明：判断当前日期是否是月末。
     * 用途：储蓄账户和信用账户在月末把累计利息入账。
     */
    bool isEndOfMonth() const;

    /*
     * 函数声明：格式化输出日期。
     * 用途：SHOW_DATE 命令调用它输出英文日期。
     */
    void printDate() const;
};

#endif // DATE_H
