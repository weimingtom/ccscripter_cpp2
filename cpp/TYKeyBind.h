// =============================================================================
//  ty/TYKeyBind.h
//  移植元：source/TYKeyBind.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  原実装は keybind.plist（キーコード → セレクタ名）を読み、
//  NSSelectorFromString() で SEL を返していた。C++ では文字列セレクタを廃止し、
//  キーコード → TYKeyAction の列挙へ写像する（PORTING_GUIDE §6.6）。
//  分派は TYMainController / TYMenuModeView 側の switch で行う。
//
//  Japanese.lproj/keybind.plist に現れるアクションは 4 種類：
//      125 -> down_action, 126 -> up_action,
//       36 -> select_action, 49 -> select_action, 76 -> select_action,
//       51 -> cancel_action:, 53 -> cancel_action:
//  （125/126 = ↑/↓, 36 = Return, 49 = Space, 51 = Delete, 53 = Escape, 76 = Enter）
// =============================================================================
#ifndef TY_TYKEYBIND_H
#define TY_TYKEYBIND_H

#include <string>

#include "Foundation.h"

namespace ty {

inline constexpr char KEYBIND_FILENAME[] = "keybind.plist";

// 原 keybind.plist が持つアクション（セレクタ）の列挙。
enum class TYKeyAction {
    None = 0,      // 該当なし（原 nil セレクタ）
    SelectAction,  // 原 select_action
    CancelAction,  // 原 cancel_action:
    UpAction,      // 原 up_action
    DownAction,    // 原 down_action
};

// 原 extern SEL TYSelectorForKeycode(unsigned short aCode);
class TYKeyBind {
public:
    // キーコードからアクションを引く（未登録なら TYKeyAction::None）。
    static TYKeyAction actionForKeyCode(int keyCode);

    // plist の読み込み。
    // path が空、または読めない場合は「組み込みの既定表」を使う
    // （原実装はメインバンドルの keybind.plist にフォールバックしていた）。
    static bool load(const std::string& path);
    static bool loadDefault();
    static void reset();
    static bool isLoaded();

    // plist の文字列（"select_action" 等）と列挙の相互変換。
    static TYKeyAction actionFromName(const std::string& name);
    static std::string nameForAction(TYKeyAction action);
};

}  // namespace ty

#endif  // TY_TYKEYBIND_H
