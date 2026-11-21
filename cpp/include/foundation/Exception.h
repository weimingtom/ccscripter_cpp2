// =============================================================================
//  ty/foundation/Exception.h
//  NSException 相当。原コードの [NSException raise:@"NAME" format:@"..."] を
//  ty::raise(name, reason) に置き換える。
// =============================================================================
#ifndef TY_FOUNDATION_EXCEPTION_H
#define TY_FOUNDATION_EXCEPTION_H

#include <stdexcept>
#include <string>

namespace ty {

class Exception : public std::runtime_error {
public:
    Exception(std::string name, const std::string& reason)
        : std::runtime_error(name + ": " + reason), name_(std::move(name)), reason_(reason) {}

    const std::string& name() const { return name_; }
    const std::string& reason() const { return reason_; }

private:
    std::string name_;
    std::string reason_;
};

// 原 [NSException raise:format:] 相当。必ず throw する。
[[noreturn]] inline void raise(const std::string& name, const std::string& reason) {
    throw Exception(name, reason);
}

// 原 NSAssert / NSCAssert 相当
inline void assertFailed(const char* expr, const char* file, int line, const std::string& msg) {
    throw Exception("TYAssertionException",
                    std::string(expr) + " @ " + file + ":" + std::to_string(line) + " " + msg);
}

#define TY_ASSERT(cond, msg) \
    do {                     \
        if (!(cond)) {       \
            ::ty::assertFailed(#cond, __FILE__, __LINE__, (msg)); \
        }                    \
    } while (0)

#define TY_ASSERT1(cond, msg) TY_ASSERT(cond, msg)

// 例外名（原コードで使われているもの）
extern const char* const TYNScriptRunTimeErrorException;
extern const char* const TYNScriptSyntaxErrorException;
extern const char* const TYNotImpelementException;
extern const char* const TYNSCRInvalidContextException;
extern const char* const TYNSRangeException;
extern const char* const TYNSInvalidArgumentException;

}  // namespace ty

#endif  // TY_FOUNDATION_EXCEPTION_H
