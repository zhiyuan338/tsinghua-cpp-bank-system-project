#ifndef DATE_H
#define DATE_H

#include <iostream>

class Date
{
private:
    int year;   // 年
    int month;  // 月
    int day;    // 日

public:
    // --- 补充的 Getter 接口（开几个查看窗口） ---
    int getYear() const { return year; }
    int getMonth() const { return month; }
    int getDay() const { return day; }

    // --- 补充的功能接口 ---
    // 1. 重载小于号：用于比较两个日期的先后
    bool operator<(const Date& other) const;
    // 2. 获取当年天数：用于计算日利率（365或366）
    int getDaysInCurrentYear() const;

    // 带参构造函数
    Date(int y, int m, int d);

    // 增加天数
    void addDays(int days);

    // 计算两日期间隔天数（与另一个日期的间隔）
    int getDistance(const Date& other) const;

    // 判断是否为月末
    bool isEndOfMonth() const;

    // 格式化输出日期
    void printDate() const;
};

#endif // DATE_H
