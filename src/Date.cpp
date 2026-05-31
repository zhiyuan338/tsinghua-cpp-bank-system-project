#include "Date.h"
#include "Constants.h"
#include <iostream>
#include <iomanip>

using namespace std;

// 判断是否为闰年
bool isLeapYear(int year)
{
    return (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
}

// 获取指定年月的天数
int getDaysInMonth(int year, int month)
{
    int daysInMonth[] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

    if (month == 2 && isLeapYear(year))
        return 29;

    return daysInMonth[month];
}

// 带参构造函数，进行合法性校验
Date::Date(int y, int m, int d)
{
    // 合法性校验
    if (m < 1 || m > 12 || d < 1 || d > getDaysInMonth(y, m))
    {
        // 非法日期，默认设为 1970年1月1日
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

// 判断是否为月末
bool Date::isEndOfMonth() const
{
    return day == getDaysInMonth(year, month);
}

// 增加天数
void Date::addDays(int days)
{
    day += days;

    // 处理进位
    while (day > getDaysInMonth(year, month))
    {
        day -= getDaysInMonth(year, month);
        month++;

        if (month > 12)
        {
            month = 1;
            year++;
        }
    }

    // 处理减法情况（负数天数）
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

// 替换1：计算从某个参考日期到目标日期的总天数 (改为接收纯整数 y, m, d)
int countDaysFromReference(int y, int m, int d)
{
    int totalDays = 0;
    for (int i = Constants::INIT_YEAR; i < y; i++) {
        totalDays += isLeapYear(i) ? Constants::DAYS_PER_LEAP_YEAR : Constants::DAYS_PER_YEAR;
    }
    for (int i = 1; i < m; i++) {
        totalDays += getDaysInMonth(y, i);
    }
    totalDays += d;
    return totalDays;
}

// 替换2：计算两日期间隔天数
int Date::getDistance(const Date& other) const
{
    // 类的成员函数内部可以直接访问 year, month, day
    int days1 = countDaysFromReference(year, month, day);
    // 类的成员函数可以访问同类其他对象 (other) 的私有成员，这是 C++ 的特性
    int days2 = countDaysFromReference(other.year, other.month, other.day);

    return abs(days1 - days2);
}

// 替换3：计算星期几 (改为接收纯整数 y, m, d)
int getDayOfWeek(int y, int m, int d)
{
    int totalDays = countDaysFromReference(y, m, d);
    // 1970年1月1日是星期四（4）
    return (totalDays + 3) % 7;
}

// 替换4：格式化输出日期
void Date::printDate() const
{
    string weeks[] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" };
    string months[] = { "", "January", "February", "March", "April", "May", "June",
                        "July", "August", "September", "October", "November", "December" };

    // 调用修改后的辅助函数
    int dayOfWeek = getDayOfWeek(year, month, day);

    cout << weeks[dayOfWeek] << ", " << months[month] << " " << day << ", " << year << endl;
}

// --- 补充接口的实现 ---

// 重载小于号：按年、月、日的顺序比较
bool Date::operator<(const Date& other) const {
    if (year != other.year) return year < other.year;
    if (month != other.month) return month < other.month;
    return day < other.day;
}

// 获取当年天数：结合你已有的 isLeapYear 函数
int Date::getDaysInCurrentYear() const {
    return isLeapYear(year) ? Constants::DAYS_PER_LEAP_YEAR : Constants::DAYS_PER_YEAR;
}