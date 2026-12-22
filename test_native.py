from pathlib import Path
import subprocess, shutil, time, tempfile, ctypes, sys
from pywinauto import Desktop
import win32gui as g
import win32api

root=Path(__file__).resolve().parent
test=root/"build"/"reader-test"
fresh="--fresh" in sys.argv
live="--dictionary" in sys.argv
if live: fresh=True
if fresh:
    test=Path(tempfile.mkdtemp(dir=root/"build"))
test.mkdir(exist_ok=True)
for file in ["SumatraPDF.exe","libmupdf.dll"]:
    shutil.copy2((root/"Reader" if live else root/"build"/"fixture")/file,test/file)
desk=Desktop()
profile=[] if fresh else ["-appdata",test/"profile"]
ps=subprocess.Popen([test/"SumatraPDF.exe",*profile,"-new-window",root/"dist/ReadingTest.pdf"])
print("PID",ps.pid,flush=True)
w=desk.window(process=ps.pid,title_re=".*ReadingTest.*Sumatra.*",visible_only=False)
try:
    time.sleep(1)
    print(ps.poll(),[(x.window_text(),x.class_name()) for x in desk.windows() if x.process_id()==ps.pid],flush=True)
    w.wait("visible",timeout=6)
    assert w.window_text().startswith("ReadingTest")
    c=next(k for k in w.children() if k.class_name()=="SUMATRA_PDF_CANVAS")
    print(c.rectangle(),flush=True)
    if fresh:
        assert c.rectangle().width()==770
        settings=desk.window(process=ps.pid,title_re=".*翻译设置",visible_only=False)
        settings.wait("visible",timeout=4)
        assert not g.SendMessage(settings.child_window(control_id=34).handle,0xf0,0,0)
        print("First-run consent passed")
    else:
        g.SendMessage(w.handle,273,42804,0)
    s=desk.window(process=ps.pid,title_re=".*翻译设置",visible_only=False)
    s.wait("visible",timeout=4)
    assert "词典" in s.child_window(control_id=30).window_text()
    assert "DeepSeek" in s.child_window(control_id=37).window_text()
    assert not g.SendMessage(s.child_window(control_id=39).handle,0xf0,0,0)
    assert g.IsWindowVisible(s.child_window(control_id=32).handle)
    if live:
        g.SendMessage(s.handle,273,30,0)
        dialog=desk.window(process=ps.pid,title="测试翻译")
        dialog.wait("visible",timeout=22)
        result="\n".join(k.window_text() for k in dialog.children())
        print(result)
        dialog.close()
        assert "大量" in result and "adjective" in result
    s.child_window(control_id=34).check()
    g.SendMessage(s.handle,273,35,0)
    s.wait_not("visible",timeout=2)
    if fresh:
        g.PostMessage(w.handle,16,0,0)
        ps.wait(5)
        ps=subprocess.Popen(ps.args)
        w=desk.window(process=ps.pid,title_re=".*ReadingTest.*Sumatra.*",visible_only=False)
        w.wait("visible",timeout=6)
        time.sleep(.7)
        assert not desk.window(process=ps.pid,title_re=".*翻译设置",visible_only=False).is_visible()
        c=next(k for k in w.children() if k.class_name()=="SUMATRA_PDF_CANVAS")
        print("Restart without setup passed")
    w.set_focus()
    assert c.rectangle().width()==770
    c.double_click_input(coords=(160,104))
    pop=desk.window(process=ps.pid,title="划词翻译",visible_only=False)
    def verify(text):
        pop.wait("visible",timeout=18)
        labels=[k.window_text() for k in pop.children()]
        print(labels,pop.rectangle(),flush=True)
        assert text in labels[1]
    verify("熵")
    before=pop.children()[0].window_text()
    g.SendMessage(pop.handle,273,24,0)
    verify("gas mixing" if live else "熵增加")
    assert pop.children()[0].window_text()==before
    if live:
        pop.capture_as_image().save(root/"build/dictionary.png")
        raise SystemExit
    g.SendMessage(pop.handle,273,24,0)
    pop.children()[2].click_input()
    time.sleep(.3)
    g.SendMessage(w.handle,273,42803,0)
    book=desk.window(process=ps.pid,title_re=".*生词本",visible_only=False)
    book.wait("visible",timeout=4)
    print(book.children()[0].texts(),flush=True)
    assert "不会" in book.children()[0].texts()
    book.close()
    w.set_focus()
    c.double_click_input(coords=(418,104))
    verify("Capacity to do work")
    assert "Open Dictionary" in pop.children()[0].window_text()
    g.SendMessage(c.handle,0x201,1,132+(165<<16))
    g.SendMessage(c.handle,0x200,1,473+(165<<16))
    g.SendMessage(c.handle,0x202,0,473+(165<<16))
    verify("热平衡")
    assert pop.rectangle().top>=c.rectangle().top+165
    w.capture_as_image().crop((10,0,778,385)).save(root/"build/reader.png")
    c.click_input(coords=(525,240))
    pop.wait_not("visible",timeout=2)
    if not ctypes.windll.kernel32.GetPrivateProfileIntW("reader","hover",0,str(test/"data/settings.ini")):
        g.SendMessage(w.handle,273,42802,0)
    win32api.SetCursorPos((c.rectangle().left+170,c.rectangle().top+165))
    verify("热平衡")
    print("Native passed")
finally:
    if ps.poll() is None and w.exists(timeout=.2) and w.window_text().startswith("ReadingTest"):
        g.PostMessage(w.handle,16,0,0)
        ps.wait(5)
        if fresh:
            assert (test/"SumatraPDF-settings.txt").exists()
