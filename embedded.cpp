#define EMBEDDED
#include "main.cpp"

namespace ReaderTranslation {
static bool ensureReady(){
    static bool ready=[]{
        try { return init(GetModuleHandle(nullptr))==0; }
        catch(...){MessageBox(nullptr,L"生词库初始化失败。",L"译读",MB_ICONERROR);return false;}
    }();
    return ready;
}
void cancel(HWND canvas){
    if(host&&job.canvas==canvas){
        hide();
        KillTimer(host,3);
    }
}
void updateMenu(HMENU m){
    if(GetMenuItemID(m,0)!=TranslateNow||!ensureReady())return;
    CheckMenuItem(m,TranslateAuto,paused?MF_UNCHECKED:MF_CHECKED);
    CheckMenuItem(m,TranslateHover,hover?MF_CHECKED:MF_UNCHECKED);
}
void addMenu(HMENU parent){
    HMENU m=CreatePopupMenu();
    AppendMenu(m,0,TranslateNow,L"翻译选中内容");
    AppendMenu(m,0,TranslateAuto,L"划词自动翻译");
    AppendMenu(m,0,TranslateHover,L"悬停译行");
    AppendMenu(m,MF_SEPARATOR,0,nullptr);
    AppendMenu(m,0,TranslateBook,L"生词本");
    AppendMenu(m,0,LearningStats,L"学习统计");
    AppendMenu(m,0,HighlightOptions,L"生词高亮设置");
    AppendMenu(m,0,TranslateSettings,L"翻译设置");
    AppendMenu(parent,MF_POPUP,(UINT_PTR)m,L"译读(&T)");
}
void command(int id){
    if(!ensureReady())return;
    if(id==LearningStats||id==HighlightOptions){SendMessage(host,WM_COMMAND,id,0);return;}
    if(id==TranslateAuto || id==TranslateHover){
        hide();
        if(id==TranslateAuto)paused=!paused;
        else hover=!hover;
        WritePrivateProfileString(L"reader",L"auto",paused?L"0":L"1",ini.c_str());
        WritePrivateProfileString(L"reader",L"hover",hover?L"1":L"0",ini.c_str());
        if(online||(!hover&&id==TranslateHover)||(paused&&id==TranslateAuto))return;
    }
    SendMessage(host,WM_COMMAND,id==TranslateBook?1:2,0);
}
void startup(){
    if(ensureReady()&&!GetPrivateProfileInt(L"api",L"split",0,ini.c_str()))
        PostMessage(host,WM_COMMAND,2,0);
}
bool canHover(){return host&&online&&hover;}
void translate(HWND canvas,const wchar_t* source,RECT bounds,bool line,bool manual){
    if(!source||!*source||!ensureReady()||(!manual&&!line&&paused))return;
    if(!online){
        if(manual)command(TranslateSettings);
        return;
    }
    S text(source);
    if(text.size()>2000){
        if(!line)MessageBox(GetAncestor(canvas,GA_ROOT),L"请选择不超过 2000 个字符的内容。",L"译读",MB_OK);
        return;
    }
    auto first=text.find_first_not_of(L"\t\r\n ");
    if(first==S::npos)return;
    text=text.substr(first,text.find_last_not_of(L"\t\r\n ")-first+1);
    if(text.find_first_of(L"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ")==S::npos)return;
    POINT a{bounds.left,bounds.top},b{bounds.left+34,bounds.bottom};
    ClientToScreen(canvas,&a);ClientToScreen(canvas,&b);
    if(line&&job.source==text&&job.canvas==canvas&&job.id==epoch&&job.b.y==b.y)return;
    hide();
    job={canvas,a,b,line?L"line":L"auto",epoch.load(),move(text)};
    job.document=currentDocument;job.page=currentPage;
    SetWindowLongPtr(pop,GWLP_HWNDPARENT,(LONG_PTR)GetAncestor(canvas,GA_ROOT));
    SetTimer(host,1,50,nullptr);
    SetTimer(host,3,200,nullptr);
}
}
