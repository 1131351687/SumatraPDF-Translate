"""Exercise migration, actual painted pixels, and local history without API calls."""
import shutil, sqlite3, subprocess, tempfile, time
from pathlib import Path
from pywinauto import Desktop
import win32gui as g

root=Path(__file__).resolve().parent
folder=Path(tempfile.mkdtemp(dir=root/'build'))
for name in ['SumatraPDF.exe','libmupdf.dll']:
    shutil.copy2(root/'build/fixture'/name,folder/name)
data=folder/'data'
data.mkdir()
(data/'settings.ini').write_text('[api]\nsplit=1\nenabled=1\n')
db=sqlite3.connect(data/'words.db')
db.execute('CREATE TABLE words(word TEXT PRIMARY KEY,zh TEXT,n INTEGER,state TEXT,day TEXT,stamp TEXT)')
db.executemany("INSERT INTO words VALUES(?,?,?,?,'2020-01-01','20200101')",[
    ('entropy','熵',2,'查过'),('equilibrium','平衡',1,'不会'),('energy','能量',12,'已掌握')])
db.commit()
desk=Desktop()
def command(win,id):
    g.SendMessage(win.handle,273,id,0)
    time.sleep(.2)
def window(title):
    win=desk.window(process=ps.pid,title_re='.*'+title+'.*',visible_only=False)
    win.wait('visible',timeout=6)
    return win
def child(win,id):return win.child_window(control_id=id)
def color(x):
    time.sleep(.2)
    img=canvas.capture_as_image()
    pixels=[img.getpixel((i,j)) for i in range(x,x+40) for j in range(96,114)]
    p=max(pixels,key=sum)
    print(x,p,flush=True)
    return p[0]-p[2]>30
for run in range(2):
    pdf=folder/f'ReadingTest{run}.pdf'
    shutil.copy2(root/'dist/ReadingTest.pdf',pdf)
    ps=subprocess.Popen([folder/'SumatraPDF.exe','-new-window',pdf])
    w=window('ReadingTest')
    try:
        time.sleep(.7)
        w.set_focus()
        canvas=next(c for c in w.children() if c.class_name()=='SUMATRA_PDF_CANVAS')
        assert canvas.rectangle().width()==770
        if run:
            assert color(140) and not color(256)
            command(w,42805)
            s=window('学习统计')
            child(s,64).select(1)
            assert '查询 0 次' in child(s,60).window_text()
            s.close()
            continue
        assert not color(140) and color(256) and not color(410)
        canvas.double_click_input(coords=(160,104))
        pop=window('划词翻译')
        command(pop,24)
        canvas.click_input(coords=(545,335))
        assert color(140)
        assert db.execute('SELECT word,page,source FROM lookups').fetchall()==[('entropy',1,'UApiPro')]
        command(w,42805)
        s=window('学习统计')
        print(child(s,60).window_text())
        assert '查询 16 次' in child(s,60).window_text()
        child(s,61).select(1)
        print('today',child(s,60).window_text(),child(s,61).texts())
        child(s,64).select(1)
        print('current',child(s,60).window_text(),child(s,64).texts(),child(s,65).texts())
        assert '查询 1 次' in child(s,60).window_text()
        child(s,61).select(0)
        child(s,64).select(0)
        child(s,62).select(1)
        grid=child(s,65)
        assert grid.item_count()==1 and 'equilibrium' in grid.texts()
        s.capture_as_image().save(root/'build/learning.png')
        grid.get_item(0).select()
        command(s,68)
        assert grid.item_count()==0
        s.close()
        w.set_focus()
        assert not color(256)
        command(w,42806)
        opts=window('生词高亮设置')
        opts.capture_as_image().save(root/'build/highlight.png')
        child(opts,74).set_edit_text('4')
        command(opts,76)
        assert not color(140)
        command(w,42806)
        child(opts,74).set_edit_text('2')
        child(opts,72).check()
        command(opts,76)
        assert color(140)
    finally:
        if ps.poll() is None and w.exists(timeout=.2) and w.window_text().startswith('ReadingTest'):
            g.PostMessage(w.handle,16,0,0)
            ps.wait(5)
assert db.execute('SELECT n,state FROM words WHERE word="entropy"').fetchone()==(3,'待复习')
assert db.execute('PRAGMA integrity_check').fetchone()==('ok',)
print('Learning passed')
