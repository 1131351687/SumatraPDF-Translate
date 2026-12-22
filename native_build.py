"""Build the x64 DLL edition against the installed 3.6.1 MuPDF DLL."""
from pathlib import Path
import os
import sys
import shutil
import subprocess
import xml.etree.ElementTree as ET

root=Path(__file__).resolve().parent
b=root/"build"
src=b/"sumatrapdf-3.6.1rel"
vs=src/"vs2022"
vc=next((b/"VCtools/Contents/VC/Tools/MSVC").iterdir())
bin=vc/"bin/Hostx64/x64"
sdk=b/"sdk/c"
inc=sdk/"Include/10.0.26100.0"
obj=b/"native"
fixture="--fixture" in sys.argv
out=b/"fixture" if fixture else root/"Reader"
out.mkdir(exist_ok=True)
obj.mkdir(exist_ok=True)
os.environ["TEMP"]=os.environ["TMP"]=str(obj)
os.environ["PATH"]=str(bin)+";"+os.environ["PATH"]
os.environ["INCLUDE"]=";".join(map(str,[vc/"include"]+[inc/n for n in ("ucrt","shared","um","winrt","cppwinrt")]))
os.environ["LIB"]=";".join(map(str,[vc/"lib/x64",b/"libs/c/ucrt/x64",b/"libs/c/um/x64"]))

def run(exe,*args):
    subprocess.run([exe,*args],cwd=vs,check=True)

def values(node,tag):
    return [s for s in node.findtext("{*}"+tag,"").split(";") if s and not s.startswith("%")]

objects=[]
for project in ("chm","unarrlib","unrar","utils","SumatraPDF-dll"):
    tree=ET.parse(vs/(project+".vcxproj"))
    cfg=next(i for i in tree.findall(".//{*}ItemDefinitionGroup") if "Release|x64" in i.get("Condition"))
    cc=cfg.find("{*}ClCompile")
    folder=obj/project
    folder.mkdir(exist_ok=True)
    flags=["/nologo","/c","/MT","/MP6","/O1","/Gy","/Zc:__cplusplus","/w","/DUNICODE","/D_UNICODE","/Fo"+str(folder)+"\\"]
    flags+=["/D"+x for x in values(cc,"PreprocessorDefinitions") if x!="DISABLE_DOCUMENT_RESTRICTIONS"]
    flags+=["/I"+x for x in values(cc,"AdditionalIncludeDirectories")]
    if cc.find("{*}LanguageStandard") is not None:flags.append("/std:c++latest")
    if project=="unrar":flags+=["/EHsc","/source-charset:.1252"]
    else: flags.append("/utf-8")
    files=[]
    for node in tree.findall(".//{*}ClCompile[@Include]"):
        if any("Release|x64" in e.get("Condition","") and e.text=="true" for e in node.findall("{*}ExcludedFromBuild")):continue
        f=Path(node.get("Include"))
        o=folder/(f.stem+".obj")
        objects.append(o)
        if not o.exists() or o.stat().st_mtime < (vs/f).stat().st_mtime:files.append(f)
    if files:run(bin/"cl.exe",*flags,*files)

if (root/"embedded.cpp").exists():
    plugin=obj/("fixture.obj" if fixture else "translate.obj")
    run(bin/"cl.exe",*(["/DTRANSLATION_FIXTURE"] if fixture else []),"/nologo","/c","/MT","/O1","/Gy","/utf-8","/EHsc","/std:c++17","/DUNICODE","/D_UNICODE","/Fo"+str(plugin),root/"embedded.cpp")
    objects.append(plugin)
run(sdk/"bin/10.0.26100.0/x64/rc.exe","/nologo","/I","..\\src","/fo",obj/"app.res","..\\src\\SumatraPDF.rc")
run(bin/"lib.exe","/nologo","/machine:x64","/def:..\\src\\libmupdf.def","/out:"+str(obj/"libmupdf.lib"))
link=cfg.find("{*}Link")
args=["/nologo","/subsystem:windows","/opt:ref,icf","/entry:WinMainCRTStartup","/out:"+str(out/"SumatraPDF.exe")]
args.append("/alternatename:?ddjvu_free@@YAXPEAX@Z=ddjvu_free")
args+=["/libpath:"+p for p in values(link,"AdditionalLibraryDirectories")]
args+=[x for x in values(link,"AdditionalDependencies") if x!="delayimp.lib"]
args+="kernel32.lib user32.lib gdi32.lib winspool.lib comdlg32.lib advapi32.lib shell32.lib ole32.lib oleaut32.lib uuid.lib odbc32.lib odbccp32.lib winhttp.lib winsqlite3.lib".split()
args.extend([obj/"app.res",obj/"libmupdf.lib",*objects])
response=obj/"link.rsp"
response.write_text("\n".join(f'"{p}"' for p in args))
run(bin/"link.exe","@"+str(response))
shutil.copy2("C:/Program Files/SumatraPDF/libmupdf.dll",out)
shutil.copy2(root/"dist/JSON-LICENSE.txt",out)
