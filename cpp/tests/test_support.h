// =============================================================================
//  cpp/tests/test_support.h
//  テスト用の最小チェックフレームワーク（外部依存なし・ヘッダのみ）。
//
//  依存は <cstdio> / <string> / <vector> だけに限定する（どのテストからでも
//  使えるようにするため）。使い方は各テストの main() の先頭で
//
//      ts::setFile("foundation_containers_test.cpp");
//      TS_RUN(testSomething);          // テスト関数 1 つ（例外は失敗として記録）
//      TS_CHECK(1 + 1 == 2);
//      TS_CHECK_EQ(dict.count(), (size_t)3);
//      TS_CHECK_NEAR(value, 1.5, 1e-9);
//      return ts::finish();
//
//  最後に "<file>: <n> checks, <m> failures" を必ず 1 行出力し、
//  finish() は失敗があれば 1 を返す（テスト実行ファイルの終了コード）。
// =============================================================================
#ifndef TY_TESTS_TEST_SUPPORT_H
#define TY_TESTS_TEST_SUPPORT_H

#include <cstdio>
#include <string>
#include <vector>

namespace ts {

// -----------------------------------------------------------------------------
// 状態（テスト 1 ファイル = プロセス 1 つなので関数ローカル static で十分）
// -----------------------------------------------------------------------------
struct Context {
    std::string file = "test";
    int checks = 0;
    int failures = 0;
    std::vector<std::string> messages;
};

inline Context& context() {
    static Context instance;
    return instance;
}

// レポートに出すファイル名を設定する。
inline void setFile(const char* name) {
    context().file = (name != nullptr && name[0] != '\0') ? std::string(name) : std::string("test");
}

inline int checks() { return context().checks; }
inline int failures() { return context().failures; }

// -----------------------------------------------------------------------------
// 値を短い文字列にする（失敗メッセージ用）
// -----------------------------------------------------------------------------
inline std::string quote(const std::string& value) { return "\"" + value + "\""; }

inline std::string toText(const std::string& value) { return quote(value); }
inline std::string toText(const char* value) {
    return quote(value != nullptr ? std::string(value) : std::string());
}
inline std::string toText(bool value) { return value ? "true" : "false"; }
// 数値（int / long / size_t / float / double など）はそのまま文字列化する。
template <class T>
inline std::string toText(const T& value) {
    return std::to_string(value);
}

// -----------------------------------------------------------------------------
// 失敗の記録
// -----------------------------------------------------------------------------
inline void recordFailure(const std::string& message, const char* file, int line) {
    Context& state = context();
    ++state.failures;
    char location[1024];
    std::snprintf(location, sizeof(location), "%s:%d: %s", (file != nullptr ? file : "?"), line,
                  message.c_str());
    state.messages.push_back(location);
    std::printf("  FAIL %s\n", location);
}

// -----------------------------------------------------------------------------
// チェック
// -----------------------------------------------------------------------------
inline bool check(bool condition, const char* expression, const char* file, int line) {
    ++context().checks;
    if (condition) {
        return true;
    }
    recordFailure(std::string("TS_CHECK: ") + (expression != nullptr ? expression : "?"), file,
                  line);
    return false;
}

template <class A, class B>
inline bool checkEqual(const A& left, const B& right, const char* leftText, const char* rightText,
                       const char* file, int line) {
    ++context().checks;
    if (left == right) {
        return true;
    }
    recordFailure(std::string("TS_CHECK_EQ: ") + leftText + " == " + rightText +
                      "  (left=" + toText(left) + ", right=" + toText(right) + ")",
                  file, line);
    return false;
}

inline bool checkNear(double left, double right, double epsilon, const char* leftText,
                      const char* rightText, const char* file, int line) {
    ++context().checks;
    const double difference = (left > right) ? (left - right) : (right - left);
    if (difference <= epsilon) {
        return true;
    }
    recordFailure(std::string("TS_CHECK_NEAR: ") + leftText + " ~= " + rightText +
                      "  (left=" + toText(left) + ", right=" + toText(right) +
                      ", epsilon=" + toText(epsilon) + ")",
                  file, line);
    return false;
}

// テスト関数から例外が漏れた場合に「プロセスを落とす」のではなく
// 1 件の失敗として記録するためのヘルパ（TS_RUN マクロから使う）。
inline void recordUncaught(const char* what, const char* file, int line) {
    ++context().checks;
    recordFailure(std::string("uncaught exception escaped ") + (what != nullptr ? what : "?"), file,
                  line);
}

// -----------------------------------------------------------------------------
// 集計・レポート
// -----------------------------------------------------------------------------
inline int summary() {
    Context& state = context();
    std::printf("%s: %d checks, %d failures\n", state.file.c_str(), state.checks, state.failures);
    std::fflush(stdout);
    return state.failures;
}

// main() の戻り値にそのまま使う。
inline int finish() { return (summary() == 0) ? 0 : 1; }

}  // namespace ts

// -----------------------------------------------------------------------------
// マクロ
// -----------------------------------------------------------------------------
#define TS_CHECK(condition) ::ts::check((condition), #condition, __FILE__, __LINE__)

#define TS_CHECK_EQ(left, right) ::ts::checkEqual((left), (right), #left, #right, __FILE__, __LINE__)

#define TS_CHECK_NEAR(left, right, epsilon) \
    ::ts::checkNear((left), (right), (epsilon), #left, #right, __FILE__, __LINE__)

// テスト関数 1 つを実行する。想定外の例外が飛んでもプロセスを落とさず、
// 「1 件の失敗」として集計する（終了コードは非 0 になる）。
#define TS_RUN(function)                                     \
    do {                                                     \
        try {                                                \
            function();                                      \
        } catch (...) {                                      \
            ::ts::recordUncaught(#function, __FILE__, __LINE__); \
        }                                                    \
    } while (0)

#endif  // TY_TESTS_TEST_SUPPORT_H
