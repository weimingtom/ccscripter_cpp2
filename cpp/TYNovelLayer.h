// =============================================================================
//  ty/TYNovelLayer.h
//  移植元：source/TYNovelLayer.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
// =============================================================================
#ifndef TY_TYNOVELLAYER_H
#define TY_TYNOVELLAYER_H

#include <string>
#include <vector>

#include "Foundation.h"

namespace ty {

class TYLookbackLayer;

// 文字とテキストウインドウのレイヤー。
//
// 移植メモ：
//   原コードは NSObject で、bufferImage へ -forwardInvocation: により全ての
//   メッセージを転送していた（TYStageManager は novelLayer を NSImage として
//   compositeToPoint: している）。C++ には動的転送が無いため Image の派生
//   クラスとし、bufferImage は自分のビットマップがその役割を果たす
//   （原メンバ bufferImage は廃止）。
//   id delegate は実体が TYStageManager（-drawTextWindow / -drawAttStr:atColumn:atRow:
//   を呼ぶ）。TYStageManager 側が本クラスを前方宣言で持つため Object* に留める。
class TYNovelLayer : public Image {
public:
    // 原 -initNovelLayer
    TYNovelLayer();
    ~TYNovelLayer() override = default;

    std::string className() const override { return "TYNovelLayer"; }

    // Making and Settings
    void setManager(Object* manager);

    void pushAttributedString(Ptr<AttributedString> str);
    void pushNewLine();
    Ptr<TYLookbackLayer> lookbackObject();
    Array stringArray() const;
    Array voiceArray() const { return voiceArray_; }

    std::string getText() const;

    void drawImage();

    // 再描画（原 .m 内の private メソッド。TYStageManager から呼ばれるため宣言する）
    void recache();

    // implementation of NSCoding
    void encodeWithCoder(Coder& coder) const;
    bool decodeWithCoder(Coder& coder);

protected:
    Object* delegate = nullptr;  // 実体は TYStageManager
    std::vector<Ptr<AttributedString>> textArray;  // 原 NSMutableArray *textArray
    Ptr<AttributedString> tempString;              // 原 NSMutableAttributedString*
    bool needRefresh = false;
    bool isDrawTextWindow = false;
    int nowColumn = 0;
    int nowRow = 0;
    Array voiceArray_;  // 原 NSMutableArray *voiceArray（同名 getter があるため末尾 _）
};

// 原 extern NSString* const（定義は .cpp）
extern const std::string TYPathVoiceLookbackData;
extern const std::string TYPointVoiceLookbackData;

}  // namespace ty

#endif  // TY_TYNOVELLAYER_H
