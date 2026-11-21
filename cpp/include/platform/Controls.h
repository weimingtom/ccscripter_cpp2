// =============================================================================
//  ty/platform/Controls.h
//  NSControl / NSButton / NSTextField / NSSlider / NSStepper / NSTableView /
//  NSImageView / NSBezierPath 相当の最小実装。
//  nib で作られていた UI をコードで組み立てるためのモデルクラス。
// =============================================================================
#ifndef TY_PLATFORM_CONTROLS_H
#define TY_PLATFORM_CONTROLS_H

#include <functional>
#include <string>
#include <vector>

#include "foundation/Color.h"
#include "foundation/Image.h"
#include "foundation/Types.h"
#include "platform/View.h"

namespace ty {

// 原 NSControl
class Control : public View {
public:
    Control() = default;
    explicit Control(Rect frame) : View(frame) {}

    std::string className() const override { return "Control"; }

    void setTarget(std::function<void()> action) { action_ = std::move(action); }
    std::function<void()> target() const { return action_; }
    void setAction(std::function<void()> action) { action_ = std::move(action); }
    void performClick() {
        if (enabled_ && action_) action_();
    }

    bool isEnabled() const { return enabled_; }
    void setEnabled(bool enabled) { enabled_ = enabled; }

    int tag() const { return tag_; }
    void setTag(int tag) { tag_ = tag; }

    int intValue() const { return intValue_; }
    void setIntValue(int value) { intValue_ = value; }
    double floatValue() const { return floatValue_; }
    void setFloatValue(double value) { floatValue_ = value; }
    const std::string& stringValue() const { return stringValue_; }
    void setStringValue(const std::string& value) { stringValue_ = value; }

    // NSOnState / NSOffState / NSMixedState
    int state() const { return state_; }
    void setState(int state) { state_ = state; }

    int selectedTag() const { return selectedTag_; }
    void setSelectedTag(int tag) { selectedTag_ = tag; }

protected:
    std::function<void()> action_;
    bool enabled_ = true;
    int tag_ = 0;
    int intValue_ = 0;
    double floatValue_ = 0.0;
    std::string stringValue_;
    int state_ = 0;
    int selectedTag_ = 0;
};

class Button : public Control {
public:
    Button() = default;
    explicit Button(Rect frame) : Control(frame) {}
    std::string className() const override { return "Button"; }

    const std::string& title() const { return title_; }
    void setTitle(const std::string& title) { title_ = title; }
    // 原 -setButtonType: は無視してよい（無頭）
    void setBezelStyle(int style) { bezelStyle_ = style; }

private:
    std::string title_;
    int bezelStyle_ = 0;
};

class TextField : public Control {
public:
    TextField() = default;
    explicit TextField(Rect frame) : Control(frame) {}
    std::string className() const override { return "TextField"; }

    bool isEditable() const { return editable_; }
    void setEditable(bool editable) { editable_ = editable; }
    bool isSelectable() const { return selectable_; }
    void setSelectable(bool selectable) { selectable_ = selectable; }
    void setAlignment(int alignment) { alignment_ = alignment; }

private:
    bool editable_ = true;
    bool selectable_ = true;
    int alignment_ = 0;
};

class Slider : public Control {
public:
    Slider() = default;
    explicit Slider(Rect frame) : Control(frame) {}
    std::string className() const override { return "Slider"; }
    double minValue() const { return minValue_; }
    double maxValue() const { return maxValue_; }
    void setMinValue(double v) { minValue_ = v; }
    void setMaxValue(double v) { maxValue_ = v; }

private:
    double minValue_ = 0.0;
    double maxValue_ = 1.0;
};

class Stepper : public Control {
public:
    Stepper() = default;
    explicit Stepper(Rect frame) : Control(frame) {}
    std::string className() const override { return "Stepper"; }
};

class ImageView : public View {
public:
    ImageView() = default;
    explicit ImageView(Rect frame) : View(frame) {}
    std::string className() const override { return "ImageView"; }
    Ptr<Image> image() const { return image_; }
    void setImage(Ptr<Image> image) { image_ = std::move(image); }
    void setImageScaling(int scaling) { scaling_ = scaling; }

private:
    Ptr<Image> image_;
    int scaling_ = 0;
};

// 原 NSTableView（データソースはコールバックで表現）
class TableView : public View {
public:
    TableView() = default;
    explicit TableView(Rect frame) : View(frame) {}
    std::string className() const override { return "TableView"; }

    using RowProvider = std::function<std::vector<std::string>(int column)>;
    using CountProvider = std::function<int()>;
    using SelectHandler = std::function<void(int row)>;

    void setDataSource(CountProvider count, RowProvider row) {
        count_ = std::move(count);
        row_ = std::move(row);
    }
    void setSelectHandler(SelectHandler handler) { select_ = std::move(handler); }
    void setDoubleAction(std::function<void()> action) { doubleAction_ = std::move(action); }

    int numberOfRows() const { return count_ ? count_() : 0; }
    void reloadData() { setNeedsDisplay(true); }

    int selectedRow() const { return selectedRow_; }
    void selectRow(int row);

private:
    CountProvider count_;
    RowProvider row_;
    SelectHandler select_;
    std::function<void()> doubleAction_;
    int selectedRow_ = -1;
};

// 原 NSBezierPath（矩形・線のみ）
class BezierPath : public Object {
public:
    BezierPath() = default;
    static BezierPath bezierPathWithRect(Rect rect);

    void moveTo(Point point);
    void lineTo(Point point);
    void appendRect(Rect rect);

    void setLineWidth(double width) { lineWidth_ = width; }
    void setColor(const Color& color) { color_ = color; }
    void stroke();
    void fill();

    const std::vector<Point>& points() const { return points_; }
    Rect bounds() const;

private:
    std::vector<Point> points_;
    double lineWidth_ = 1.0;
    Color color_ = Color::blackColor();
};

}  // namespace ty

#endif  // TY_PLATFORM_CONTROLS_H
