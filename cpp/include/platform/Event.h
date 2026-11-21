// =============================================================================
//  ty/platform/Event.h
//  NSEvent / NSCursor 相当。
// =============================================================================
#ifndef TY_PLATFORM_EVENT_H
#define TY_PLATFORM_EVENT_H

#include <string>

#include "foundation/Object.h"
#include "foundation/Types.h"

namespace ty {

// NSEventModifierFlags 相当（値は Cocoa に合わせる）
enum ModifierFlags : unsigned int {
    NoModifierMask = 0u,
    CapsLockKeyMask = 1u << 16,
    ShiftKeyMask = 1u << 17,
    ControlKeyMask = 1u << 18,
    OptionKeyMask = 1u << 19,
    CommandKeyMask = 1u << 20,
    NumericPadKeyMask = 1u << 21,
    HelpKeyMask = 1u << 22,
    FunctionKeyMask = 1u << 23,
};

class Event : public Object {
public:
    enum class Type {
        LeftMouseDown,
        LeftMouseUp,
        RightMouseDown,
        RightMouseUp,
        MouseMoved,
        KeyDown,
        KeyUp,
        ScrollWheel,
        FlagsChanged,
        Other,
    };

    Event() = default;
    explicit Event(Type type) : type_(type) {}

    std::string className() const override { return "Event"; }

    Type type() const { return type_; }
    void setType(Type type) { type_ = type; }

    // 原 -locationInWindow
    Point locationInWindow() const { return location_; }
    void setLocationInWindow(Point point) { location_ = point; }

    // 原 -modifierFlags
    unsigned int modifierFlags() const { return modifierFlags_; }
    void setModifierFlags(unsigned int flags) { modifierFlags_ = flags; }

    // 原 -keyCode
    int keyCode() const { return keyCode_; }
    void setKeyCode(int code) { keyCode_ = code; }

    // 原 -deltaY / -deltaX（スクロール）
    double deltaY() const { return deltaY_; }
    void setDeltaY(double delta) { deltaY_ = delta; }
    double deltaX() const { return deltaX_; }
    void setDeltaX(double delta) { deltaX_ = delta; }

    // 原 -characters / -charactersIgnoringModifiers
    const std::string& characters() const { return characters_; }
    void setCharacters(const std::string& characters) { characters_ = characters; }

    bool isMouseEvent() const {
        return type_ == Type::LeftMouseDown || type_ == Type::LeftMouseUp ||
               type_ == Type::RightMouseDown || type_ == Type::RightMouseUp ||
               type_ == Type::MouseMoved;
    }

private:
    Type type_ = Type::Other;
    Point location_;
    unsigned int modifierFlags_ = 0;
    int keyCode_ = 0;
    double deltaX_ = 0.0;
    double deltaY_ = 0.0;
    std::string characters_;
};

// 原 NSCursor
class Cursor {
public:
    static void setHidden(bool hidden);
    static void setHiddenUntilMouseMoves(bool hidden);
    static bool isHidden();
};

}  // namespace ty

#endif  // TY_PLATFORM_EVENT_H
