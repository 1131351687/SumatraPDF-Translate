// Included inside ReaderTranslation. Database and painting run on the UI thread.
HWND stats,options,ranking;
S currentDocument,statsDocument;
int currentPage=0;
void setDocument(const char* path,int page){
    currentDocument=path&&*path?to_wstring(hash<string>{}(path)):L"";
    currentPage=page;
}

struct LearningOptions {
    int enabled=1,threshold=3,graded=0,opacity=30,manual=1;
} highlights;
unordered_map<S,int> shades;
struct PageMatches {S text;vector<Hit> hits;};
deque<PageMatches> pages;
bool highlighting(){return highlights.enabled&&!shades.empty();}

void setShade(const Row& row){
    const auto& key=row[0];
    auto n=_wtoi64(row[1].c_str());
    int t=highlights.threshold;
    bool unknown=row[2]==L"不会"&&highlights.manual;
    if(row[2]==L"已掌握"||(!unknown&&n<t)){shades.erase(key);return;}
    int shade=unknown?1:0;
    if(highlights.graded){
        if(n>=3*t+1)shade=2;
        else if(n>=2*t)shade=1;
    }
    shades[key]=shade;
}
void invalidateHighlights(){
    pages.clear();
    EnumThreadWindows(GetCurrentThreadId(),[](HWND frame,LPARAM)->BOOL{
        if(auto canvas=FindWindowEx(frame,nullptr,L"SUMATRA_PDF_CANVAS",nullptr))InvalidateRect(canvas,nullptr,FALSE);
        return TRUE;
    },0);
}
void rebuildHighlights(){
    shades.clear();
    for(auto& row:query(db,L"SELECT word,n,state FROM words",{},3))setShade(row);
    invalidateHighlights();
}
bool letter(wchar_t c){return (c>=L'a'&&c<=L'z')||(c>=L'A'&&c<=L'Z');}
bool connector(wchar_t c){return c==L'-'||c==L'\''||c==L'’'||c==L'‑'||c==L'‐';}
bool identifier(wchar_t c){return c==L'_'||(c>=L'0'&&c<=L'9');}
const Hit* matches(const wchar_t* text,int length,int& count,int& opacity) noexcept {
    count=0;opacity=highlights.opacity*255/100;
    if(!highlighting()||!text||length<=0)return nullptr;
    try{
        // Cache offsets, never screen coordinates or borrowed PDF pointers.
        for(auto& page:pages)if(page.text.size()==size_t(length)&&!wmemcmp(page.text.data(),text,length)){
            count=int(page.hits.size());return page.hits.data();
        }
        PageMatches page{S(text,length)};
        for(int i=0;i<length;){
            if(!letter(text[i])){++i;continue;}
            int start=i++;
            while(i<length){
                if(letter(text[i]))++i;
                else if(connector(text[i])&&i+1<length&&letter(text[i+1]))i+=2;
                else break;
            }
            if(i-start>64||(start&&identifier(text[start-1]))||(i<length&&identifier(text[i])))continue;
            auto it=shades.find(keyFor(page.text.substr(start,i-start)));
            if(it!=shades.end())page.hits.push_back({start,i,it->second});
        }
        if(pages.size()>=12)pages.pop_front();
        pages.push_back(move(page));count=int(pages.back().hits.size());return pages.back().hits.data();
    }catch(...){return nullptr;}
}

int choice(int id){return (int)SendDlgItemMessage(stats,id,CB_GETCURSEL,0,0);}
void refreshStats(){
    int period=choice(61),state=choice(62),sort=choice(63);
    bool current=choice(64)==1;
    S where=L"1";
    Row args;
    if(current){where+=L" AND document=?";args.push_back(statsDocument);}
    if(period>0){
        int days=period==1?0:period==2?6:29;
        // Use the same local calendar as the writer; winsqlite3 may omit localtime.
        SYSTEMTIME local{};GetLocalTime(&local);
        FILETIME ft{};SystemTimeToFileTime(&local,&ft);
        ULARGE_INTEGER ticks{};ticks.LowPart=ft.dwLowDateTime;ticks.HighPart=ft.dwHighDateTime;
        ticks.QuadPart-=days*864000000000ULL;
        ft.dwLowDateTime=ticks.LowPart;ft.dwHighDateTime=ticks.HighPart;
        FileTimeToSystemTime(&ft,&local);
        wchar_t cutoff[32];swprintf(cutoff,32,L"%04u-%02u-%02u",local.wYear,local.wMonth,local.wDay);
        where+=L" AND day>=?";args.push_back(cutoff);
    }
    // Legacy totals are authoritative only for all dates and all documents.
    S sql=L"WITH history AS (SELECT word,count(*) hits,count(DISTINCT day) days,max(day) last FROM lookups WHERE "+where+
          L" GROUP BY word) SELECT w.word,w.zh,";
    sql+=current||period>0?L"h.hits AS times,h.days,w.state,h.last FROM words w JOIN history h USING(word)":
        L"w.n AS times,coalesce(h.days,0),w.state,w.day FROM words w LEFT JOIN history h USING(word)";
    sql+=sort==1?L" ORDER BY 4 DESC,3 DESC,1":sort==2?L" ORDER BY 6 DESC,3 DESC,1":L" ORDER BY 3 DESC,1";
    auto rows=query(db,sql,args,6);
    long long total=0;
    int unknown=0,mastered=0,frequent=0,repeat=0,index=0;
    SendMessage(ranking,WM_SETREDRAW,FALSE,0);
    ListView_DeleteAllItems(ranking);
    for(auto& row:rows){
        auto n=_wtoi64(row[2].c_str());total+=n;
        bool high=n>=highlights.threshold;
        frequent+=high;repeat+=n>=2;unknown+=row[4]==L"不会";mastered+=row[4]==L"已掌握";
        if((state==1&&row[4]!=L"不会")||(state==2&&!high)||(state==3&&row[4]!=L"待复习")||
           (state==4&&row[4]!=L"已掌握")||(state==5&&row[4]==L"已掌握"))continue;
        LVITEM item{};item.mask=LVIF_TEXT;item.iItem=index;item.pszText=row[0].data();
        ListView_InsertItem(ranking,&item);
        for(auto& c:row[1])if(c==L'\n'||c==L'\r')c=L' ';
        if(row[3]==L"0")row[3]=L"-";
        for(int col=1;col<6;col++)ListView_SetItemText(ranking,index,col,row[col].data());
        ++index;
    }
    SendMessage(ranking,WM_SETREDRAW,TRUE,0);InvalidateRect(ranking,nullptr,TRUE);
    S summary=L"查询 "+to_wstring(total)+L" 次     单词 "+to_wstring(rows.size())+L"     不会 "+to_wstring(unknown)+
        L"     重复 "+to_wstring(repeat)+L"     高频 ≥ "+to_wstring(highlights.threshold)+L" 次："+to_wstring(frequent)+
        L"     已掌握 "+to_wstring(mastered)+L"  ("+to_wstring(rows.empty()?0:100*mastered/rows.size())+L"%)";
    SetDlgItemText(stats,60,summary.c_str());
    S info=L"列表 "+to_wstring(index)+L" 词    ·    天数、分日期和分文档统计从升级后开始";
    SetDlgItemText(stats,66,info.c_str());
}
void learningChanged(const S& key){
    for(auto& row:query(db,L"SELECT word,n,state FROM words WHERE word=?",{key},3))setShade(row);
    invalidateHighlights();
    if(IsWindowVisible(stats))refreshStats();
}
void mark(S key,S state);
void exportWords();
void openLearning(HWND window){
    if(window==stats){
        statsDocument=currentDocument;
        if(statsDocument.empty())SendDlgItemMessage(stats,64,CB_SETCURSEL,0,0);
        EnableWindow(GetDlgItem(stats,64),!statsDocument.empty());
        refreshStats();
    }else{
        CheckDlgButton(options,71,highlights.enabled);CheckDlgButton(options,72,highlights.graded);
        CheckDlgButton(options,73,highlights.manual);
        SetDlgItemInt(options,74,highlights.threshold,FALSE);SetDlgItemInt(options,75,highlights.opacity,FALSE);
    }
    ShowWindow(window,SW_NORMAL);SetForegroundWindow(window);
}
bool learningCommand(HWND h,int id,int event){
    if(id==LearningStats||id==HighlightOptions){openLearning(id==LearningStats?stats:options);return true;}
    if(h==stats){
        if(event==CBN_SELCHANGE)refreshStats();
        if(id==67||id==68){
            int index=ListView_GetNextItem(ranking,-1,LVNI_SELECTED);
            if(index>=0){wchar_t key[128]{};ListView_GetItemText(ranking,index,0,key,128);mark(key,id==67?L"不会":L"已掌握");}
        }
        if(id==69)exportWords();
        if(id==70)openLearning(options);
        return true;
    }
    if(h!=options)return false;
    if(id==76){
        int t=GetDlgItemInt(h,74,nullptr,FALSE),alpha=GetDlgItemInt(h,75,nullptr,FALSE);
        if(t<1||t>9999||alpha<5||alpha>80){MessageBox(h,L"次数范围 1–9999，颜色浓度范围 5–80%。",L"生词高亮",MB_ICONWARNING);return true;}
        LearningOptions next{int(IsDlgButtonChecked(h,71)),t,int(IsDlgButtonChecked(h,72)),alpha,int(IsDlgButtonChecked(h,73))};
        auto save=[&](const wchar_t* key,int value){return WritePrivateProfileString(L"highlight",key,to_wstring(value).c_str(),ini.c_str());};
        if(!save(L"enabled",next.enabled)||!save(L"threshold",t)||!save(L"graded",next.graded)||!save(L"opacity",alpha)||!save(L"manual",next.manual)){
            MessageBox(h,L"无法保存高亮设置。",L"生词高亮",MB_ICONERROR);return true;
        }
        highlights=next;rebuildHighlights();if(IsWindowVisible(stats))refreshStats();ShowWindow(h,SW_HIDE);
    }
    return true;
}

template<class Factory> void initLearning(Factory window){
    sqlite3_busy_timeout(db,1000);
    query(db,L"CREATE TABLE IF NOT EXISTS lookups(word TEXT NOT NULL,day TEXT NOT NULL,document TEXT,page INTEGER,source TEXT,at_utc TEXT DEFAULT CURRENT_TIMESTAMP)");
    query(db,L"CREATE INDEX IF NOT EXISTS lookups_word_day ON lookups(word,day)");
    query(db,L"CREATE INDEX IF NOT EXISTS lookups_document_day ON lookups(document,day)");
    auto read=[](const wchar_t* key,int fallback){return int(GetPrivateProfileInt(L"highlight",key,fallback,ini.c_str()));};
    highlights={read(L"enabled",1),clamp(read(L"threshold",3),1,9999),read(L"graded",0),clamp(read(L"opacity",30),5,80),read(L"manual",1)};
    rebuildHighlights();
    stats=window(L"译读  |  学习统计",884,572);
    auto combo=[](int id,int x,int width,initializer_list<const wchar_t*> items){
        HWND box=control(stats,L"COMBOBOX",L"",id,x,14,width,240,CBS_DROPDOWNLIST);
        for(auto item:items)SendMessage(box,CB_ADDSTRING,0,(LPARAM)item);
        SendMessage(box,CB_SETCURSEL,0,0);
    };
    combo(61,14,146,{L"全部时间",L"今天",L"最近 7 天",L"最近 30 天"});
    combo(64,170,134,{L"全部 PDF",L"当前 PDF"});
    combo(62,314,154,{L"全部单词",L"不会",L"高频生词",L"待复习",L"已掌握",L"未掌握"});
    combo(63,478,170,{L"查询次数降序",L"查询天数降序",L"最近查询优先"});
    control(stats,L"BUTTON",L"生词高亮设置",70,670,10,164,34);
    control(stats,L"STATIC",L"",60,14,60,825,32);
    ranking=control(stats,WC_LISTVIEW,L"",65,14,100,820,327,LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS);
    ListView_SetExtendedListViewStyle(ranking,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_LABELTIP);
    int widths[]={155,275,68,68,92,130};int i=0;
    for(auto title:{L"单词",L"释义",L"次数",L"天数",L"状态",L"最近查询"}){
        LVCOLUMN col{};col.mask=LVCF_TEXT|LVCF_WIDTH;col.cx=widths[i];col.pszText=(LPWSTR)title;ListView_InsertColumn(ranking,i,&col);++i;
    }
    control(stats,L"STATIC",L"",66,14,440,815,28);
    control(stats,L"BUTTON",L"不会",67,14,478,94,34);control(stats,L"BUTTON",L"已掌握",68,120,478,100,34);
    control(stats,L"BUTTON",L"导出全部 CSV",69,680,478,154,34);
    options=window(L"译读  |  生词高亮设置",514,395);
    control(options,L"BUTTON",L"在所有 PDF 中高亮生词",71,18,14,438,34,BS_AUTOCHECKBOX);
    control(options,L"STATIC",L"累计查询次数 ≥",0,18,66,170,30);
    control(options,L"EDIT",L"",74,203,62,90,30,WS_BORDER|ES_NUMBER);
    control(options,L"STATIC",L"颜色浓度 (%)",0,18,112,170,30);
    control(options,L"EDIT",L"",75,203,108,90,30,WS_BORDER|ES_NUMBER);
    control(options,L"BUTTON",L"按次数分级显示黄、橙、红三色",72,18,154,450,32,BS_AUTOCHECKBOX);
    control(options,L"BUTTON",L"标为“不会”时立即高亮，不受次数限制",73,18,198,450,32,BS_AUTOCHECKBOX);
    control(options,L"STATIC",L"已掌握的单词不高亮。",0,18,249,440,28);
    control(options,L"BUTTON",L"保存",76,350,291,106,36);
}
