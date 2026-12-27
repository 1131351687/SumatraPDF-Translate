#pragma once
namespace ReaderTranslation {
enum { TranslateNow=42800, TranslateAuto, TranslateHover, TranslateBook, TranslateSettings, LearningStats, HighlightOptions };
struct Hit { int start,end,shade; };
const Hit* matches(const wchar_t* text,int length,int& count,int& opacity) noexcept;
bool highlighting();
void setDocument(const char* path,int page);
void addMenu(HMENU parent);
void startup();
void updateMenu(HMENU menu);
void command(int id);
void cancel(HWND canvas);
bool canHover();
void translate(HWND canvas,const wchar_t* source,RECT bounds,bool line,bool manual);
}
