#pragma once
namespace ReaderTranslation {
enum { TranslateNow=42800, TranslateAuto, TranslateHover, TranslateBook, TranslateSettings };
void addMenu(HMENU parent);
void startup();
void updateMenu(HMENU menu);
void command(int id);
void cancel(HWND canvas);
bool canHover();
void translate(HWND canvas,const wchar_t* source,RECT bounds,bool line,bool manual);
}
