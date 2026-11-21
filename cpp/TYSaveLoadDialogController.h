// =============================================================================
//  ty/TYSaveLoadDialogController.h
//  移植元：source/TYSaveLoadDialogController.h
//  著作権表示は cpp/COPYRIGHT.txt を参照。
//
//  nib（SaveLoadDialog.nib）を使わず、ダイアログの中身は .cpp でコード構築する。
//  アウトレットは型付きメンバとして保持し、showWindow()/closeWindow() で
//  表示・非表示を行う（原 -orderFront: / -orderOut: の置き換え）。
// =============================================================================
#ifndef TY_TYSAVELOADDIALOGCONTROLLER_H
#define TY_TYSAVELOADDIALOGCONTROLLER_H

#include "Foundation.h"

namespace ty {

// TableViewのデータソース、ダイアログのController、セーブデータの管理オブジェクト、
// の３つの役割を持つ。
class TYSaveLoadDialogController : public Object {
public:
    TYSaveLoadDialogController();
    ~TYSaveLoadDialogController() override;

    std::string className() const override { return "TYSaveLoadDialogController"; }

    void dialogOk(Object* sender);
    void dialogCancel(Object* sender);
    void doubleClick(Object* sender);

    Window* window() const;
    void setTitle(const std::string& title);
    void setNumber(int number);
    int number() const;
    // 原 -setDate:number:（NSCalendarDate* → Date 値）
    void setDate(Date aDate, int number);
    void setLoaded(bool aBool);
    bool isLoaded() const;
    void setLoadMode(bool aBool);
    int selectedRow() const;

    // 原 -awakeFromNib（コード構築時に TableView の target/action を配線する）
    void awakeFromNib();

    // ---- implementation of NSTableDataSource protocol ----
    int numberOfRowsInTableView(TableView* aTableView);
    // 原 -tableView:objectValueForTableColumn:row:
    // （NSTableColumn* の代わりに identifier 文字列を受け取る）
    std::string tableViewObjectValueForTableColumn(TableView* aTableView,
                                                   const std::string& identifier, int row);

    // ---- delegate methods of NSTableView ----
    void tableViewSelectionDidChange(Notification* aNotification);

    // 原 -orderFront:self / -orderOut:self の置き換え（nib レイアウトは .cpp で構築）
    bool showWindow();
    void closeWindow();

protected:
    // 原 IBOutlet id window;（同名メソッド -window があるため改名）
    Ptr<Window> window_;
    Ptr<TableView> tableView;
    Ptr<Button> okButton;

    Dictionary dataDict;
    int dataNum = 9;
    // 原 int selectedRow;（同名メソッド -selectedRow があるため改名）
    int selectedRow_ = 0;
    bool loaded = false;
    bool loadMode = false;
};

inline constexpr int DIALOG_OK = 128;
inline constexpr int DIALOG_CANCEL = 129;

}  // namespace ty

#endif  // TY_TYSAVELOADDIALOGCONTROLLER_H
