/*
 * 文件：Date.cpp
 * 功能：实现 Date 类的日期合法性检查、加减天数、日期比较、间隔天数和格式化输出。
 * 系统位置：日期模块是利息、定期到期、信用免息期、SHOW_DATE 命令的基础。
 * 依赖模块：依赖 Date.h 声明类，依赖 Constants.h 获取初始日期和平闰年天数，依赖 iostream/iomanip 输出日期。
 * C++知识点：成员函数定义、辅助函数、数组、循环、const 函数、对象访问、运算符重载。
 */
#include "Date.h"
#include "Constants.h"
#include <iostream>
#include <iomanip>

using namespace std;

/*
 * 函数：isLeapYear
 * 作用：判断某一年是否为闰年。
 * 参数：year 表示年份。
 * 返回值：true 表示闰年，false 表示平年。
 * 状态修改：不修改任何对象，是 Date.cpp 内部使用的辅助函数。
 * 答辩解释：日期计算必须知道 2 月是 28 天还是 29 天，所以需要闰年判断。
 */
// 判断是否为闰年
bool isLeapYear(int year)
{
    // 闰年规则：能被 400 整除，或者能被 4 整除但不能被 100 整除。
    return (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
}

/*
 * 函数：getDaysInMonth
 * 作用：返回指定年份、指定月份有多少天。
 * 参数：year 年份；month 月份。
 * 返回值：该月天数。
 * 状态修改：不修改对象。
 * 可能风险：调用者应保证 month 在 1 到 12 之间；Date 构造函数会先做范围检查。
 * 知识点：使用普通数组保存每个月天数，下标 1 到 12 对应月份。
 */
// 获取指定年月的天数
int getDaysInMonth(int year, int month)
{
    // 数组：daysInMonth[1] 是 1 月天数，daysInMonth[2] 是普通年份 2 月天数。
    int daysInMonth[] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    // 特殊处理闰年的 2 月。
    if (month == 2 && isLeapYear(year))
        return 29;

    return daysInMonth[month];
}

/*
 * 函数：Date::Date
 * 作用：构造一个日期对象，并保证对象内部不会保存非法日期。
 * 参数：y 年，m 月，d 日。
 * 返回值：构造函数无返回值。
 * 状态修改：初始化 year、month、day。
 * 失败处理：如果输入日期非法，设置为 Constants 中的初始日期 1970-1-1。
 * 答辩解释：把合法性检查放在构造函数中，能保证 Date 对象一创建就是可用状态。
 */
// 带参构造函数，进行合法性校验
Date::Date(int y, int m, int d)
{
    // 输入检查：月份必须在 1 到 12，日期必须在该月合法范围内。
    if (m < 1 || m > 12 || d < 1 || d > getDaysInMonth(y, m))
    {
        // 非法日期，默认设为 1970年1月1日。
        // 这里需要注意：Date 本身没有返回错误标记，而是使用默认日期兜底。
        year = Constants::INIT_YEAR;
        month = Constants::INIT_MONTH;
        day = Constants::INIT_DAY;
    }
    else
    {
        year = y;
        month = m;
        day = d;
    }
}

/*
 * 函数：Date::isEndOfMonth
 * 作用：判断当前日期是不是所在月份的最后一天。
 * 返回值：true 表示月末，false 表示不是月末。
 * 状态修改：不修改日期对象，所以是 const 成员函数。
 * 调用关系：SavingsAccount::settleInterest 和 CreditAccount::settleInterest 用它判断何时利息入账。
 */
// 判断是否为月末
bool Date::isEndOfMonth() const
{
    return day == getDaysInMonth(year, month);
}

/*
 * 函数：Date::addDays
 * 作用：在当前日期基础上增加或减少若干天。
 * 参数：days 表示变化天数，正数向后走，负数向前走。
 * 返回值：void。
 * 状态修改：会修改 year、month、day。
 * 调用关系：BankSystem::addDay、BankSystem::setDate 间接相关，定期存款计算到期日也会调用。
 * 答辩解释：通过循环处理月和年的进位/退位，保证日期始终合法。
 */
// 增加天数
void Date::addDays(int days)
{
    // 先把天数加到 day 上，再统一处理越界。
    day += days;

    // 处理进位：如果日期超过本月天数，就减去本月天数并进入下个月。
    while (day > getDaysInMonth(year, month))
    {
        day -= getDaysInMonth(year, month);
        month++;

        // 月份超过 12 时进入下一年。
        if (month > 12)
        {
            month = 1;
            year++;
        }
    }

    // 处理减法情况（负数天数）：如果 day 小于等于 0，就退到上个月。
    while (day <= 0)
    {
        month--;
        if (month < 1)
        {
            month = 12;
            year--;
        }
        day += getDaysInMonth(year, month);
    }
}

/*

// 下面这一大段是旧版本实现，被注释掉了，不参与编译。
// 保留它可以帮助理解代码演进：原来 countDaysFromReference 直接访问 Date 私有成员，后来改成传入纯整数。

// 计算从某个参考日期到目标日期的总天数
int countDaysFromReference(const Date& d)
{
    int totalDays = 0;

    // 计算从 1970年1月1日 到该日期的天数
    for (int y = 1970; y < d.year; y++)
    {
        totalDays += isLeapYear(y) ? 366 : 365;
    }

    for (int m = 1; m < d.month; m++)
    {
        totalDays += getDaysInMonth(d.year, m);
    }

    totalDays += d.day;

    return totalDays;
}

// 计算两日期间隔天数
int Date::getDistance(const Date& other) const
{
    int days1 = countDaysFromReference(*this);
    int days2 = countDaysFromReference(other);

    return abs(days1 - days2);
}

// 计算星期几（基于 1970年1月1日为星期四）
int getDayOfWeek(const Date& d)
{
    int totalDays = countDaysFromReference(d);
    // 1970年1月1日是星期四（4）
    int dayOfWeek = (totalDays + 3) % 7;  // 3 是因为 1970年1月1日是星期四
    return dayOfWeek;  // 0=Sunday, 1=Monday, ..., 6=Saturday
}

// 格式化输出日期
void Date::printDate() const
{
    string weeks[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
    string months[] = { "", "January", "February", "March", "April", "May", "June",
                        "July", "August", "September", "October", "November", "December" };

    int dayOfWeek = getDayOfWeek(*this);

    cout << weeks[dayOfWeek] << ", " << months[month] << " " << day << ", " << year << endl;
}
*/

/*
 * 函数：countDaysFromReference
 * 作用：计算某个日期距离系统参考起点的总天数。
 * 参数：y、m、d 分别是年、月、日。
 * 返回值：从参考年份到该日期的累计天数。
 * 状态修改：不修改对象。
 * 调用关系：Date::getDistance 和 getDayOfWeek 使用它。
 */
// 替换1：计算从某个参考日期到目标日期的总天数 (改为接收纯整数 y, m, d)
int countDaysFromReference(int y, int m, int d)
{
    int totalDays = 0;

    // 逐年累加完整年份天数，闰年和平年天数不同。
    for (int i = Constants::INIT_YEAR; i < y; i++) {
        totalDays += isLeapYear(i) ? Constants::DAYS_PER_LEAP_YEAR : Constants::DAYS_PER_YEAR;
    }

    // 累加当前年份中，目标月份之前的所有月份天数。
    for (int i = 1; i < m; i++) {
        totalDays += getDaysInMonth(y, i);
    }

    // 加上本月已经经过的天数。
    totalDays += d;
    return totalDays;
}

/*
 * 函数：Date::getDistance
 * 作用：计算当前日期和另一个日期之间相隔多少天。
 * 参数：other 是另一个 Date 对象，使用 const 引用避免复制。
 * 返回值：两个日期间隔天数的绝对值。
 * 状态修改：不修改对象。
 * 调用关系：定期提前支取、投资提前赎回、信用取现次日计息会用到。
 */
// 替换2：计算两日期间隔天数
int Date::getDistance(const Date& other) const
{
    // 类的成员函数内部可以直接访问 year, month, day。
    int days1 = countDaysFromReference(year, month, day);
    // 类的成员函数可以访问同类其他对象 (other) 的私有成员，这是 C++ 的特性。
    int days2 = countDaysFromReference(other.year, other.month, other.day);

    return abs(days1 - days2);
}

/*
 * 函数：getDayOfWeek
 * 作用：根据日期计算星期几。
 * 参数：y、m、d 分别是年、月、日。
 * 返回值：0 到 6 的星期编号。
 * 状态修改：不修改对象。
 * 调用关系：Date::printDate 用它决定输出 Sunday/Monday 等字符串。
 */
// 替换3：计算星期几 (改为接收纯整数 y, m, d)
int getDayOfWeek(int y, int m, int d)
{
    int totalDays = countDaysFromReference(y, m, d);
    // 1970年1月1日是星期四（4）。这里用偏移量 3 让结果落到 0-6。
    return (totalDays + 3) % 7;
}

/*
 * 函数：Date::printDate
 * 作用：按题目要求格式化输出日期。
 * 返回值：void，直接输出到 cout。
 * 状态修改：不修改日期对象。
 * 调用关系：SHOW_DATE 命令最终调用它。
 * 流类库知识点：使用 cout 输出字符串和整数，使用数组保存星期名和月份名。
 */
// 替换4：格式化输出日期
void Date::printDate() const
{
    // string 数组：下标对应星期编号或月份编号。
    string weeks[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
    string months[] = { "", "January", "February", "March", "April", "May", "June",
                        "July", "August", "September", "October", "November", "December" };

    // 调用修改后的辅助函数，计算星期几。
    int dayOfWeek = getDayOfWeek(year, month, day);

    cout << weeks[dayOfWeek] << ", " << months[month] << " " << day << ", " << year << endl;
}

// --- 补充接口的实现 ---

/*
 * 函数：Date::operator<
 * 作用：重载小于号，比较两个日期先后。
 * 参数：other 是被比较的日期。
 * 返回值：当前日期早于 other 返回 true，否则返回 false。
 * 状态修改：不修改对象。
 * 答辩解释：日期比较集中封装后，业务代码可以写 !(currentDate < maturityDate) 表示 currentDate >= maturityDate。
 */
// 重载小于号：按年、月、日的顺序比较
bool Date::operator<(const Date& other) const {
    if (year != other.year) return year < other.year;
    if (month != other.month) return month < other.month;
    return day < other.day;
}

/*
 * 函数：Date::getDaysInCurrentYear
 * 作用：返回当前 Date 所在年份的天数。
 * 返回值：平年 365，闰年 366。
 * 状态修改：不修改对象。
 * 调用关系：储蓄和信用账户按日计算年利率时使用它。
 */
// 获取当年天数：结合你已有的 isLeapYear 函数
int Date::getDaysInCurrentYear() const {
    return isLeapYear(year) ? Constants::DAYS_PER_LEAP_YEAR : Constants::DAYS_PER_YEAR;
}
