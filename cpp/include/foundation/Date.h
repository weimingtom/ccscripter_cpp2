// =============================================================================
//  ty/foundation/Date.h
//  NSDate / NSCalendarDate 相当。待ち時間計測とログのタイムスタンプに使う。
// =============================================================================
#ifndef TY_FOUNDATION_DATE_H
#define TY_FOUNDATION_DATE_H

#include <chrono>
#include <string>

namespace ty {

class Date {
public:
    using Clock = std::chrono::system_clock;
    using TimePoint = Clock::time_point;

    Date() : time_(Clock::now()) {}
    explicit Date(TimePoint time) : time_(time) {}

    static Date now() { return Date(); }
    static Date dateWithTimeIntervalSinceNow(double interval);
    static Date dateWithTimeIntervalSince1970(double interval);
    static Date distantPast();
    static Date distantFuture();

    // 原 -timeIntervalSinceNow / -timeIntervalSinceDate:
    double timeIntervalSinceNow() const;
    double timeIntervalSinceDate(const Date& other) const;
    double timeIntervalSince1970() const;

    bool isEqualToDate(const Date& other) const;
    bool operator<(const Date& other) const { return time_ < other.time_; }
    bool operator>(const Date& other) const { return time_ > other.time_; }
    bool operator<=(const Date& other) const { return time_ <= other.time_; }
    bool operator>=(const Date& other) const { return time_ >= other.time_; }
    bool operator==(const Date& other) const { return time_ == other.time_; }

    // 原 -descriptionWithCalendarFormat:（strftime 形式）
    std::string descriptionWithCalendarFormat(const std::string& format) const;
    std::string description() const;

    TimePoint timePoint() const { return time_; }

private:
    TimePoint time_;
};

// 単調増加クロック（待ち時間・アニメーション用）
double monotonicNow();
void advanceVirtualClock(double seconds);  // テスト用
void resetVirtualClock();

}  // namespace ty

#endif  // TY_FOUNDATION_DATE_H
