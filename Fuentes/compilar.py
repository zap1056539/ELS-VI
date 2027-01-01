"""Compila una copia en Fuentes/salida con Zig 0.14.1. No instala el módulo."""
import hashlib
from pathlib import Path
import shutil
import subprocess
import sys
root = Path(__file__).resolve().parent
out = root / "salida"
out.mkdir(exist_ok=True)
(out / "archivos").mkdir(exist_ok=True)
zig = str(Path(sys.argv[1]).resolve()) if len(sys.argv)>1 else shutil.which("zig")
if not zig:
    raise SystemExit("Indica la ruta de Zig 0.14.1 como primer argumento.")
def run(*args, cwd=root):
    subprocess.run([zig,*args],cwd=cwd,check=True)
flags = ["-target","x86_64-windows-gnu","-std=c11","-Os","-s","-Wall","-Wextra","-Werror"]
run("dlltool","-m","i386:x86-64","-d","lab/ViceHook.def","-l","salida/ViceHook.lib")
for sub,name in (("lab","mod"),("installer","instalar")):
    run("rc","/fo","../salida/"+name+".res",name+".rc",cwd=root/sub)
run("cc",*flags,"-shared","lab/plugin.c","salida/ViceHook.lib","-luser32","salida/mod.res","-o","salida/ELSVI.asi")
payload = out/"archivos"/"ELSVI.asi"
shutil.copyfile(out/"ELSVI.asi",payload)
h = hashlib.sha256(payload.read_bytes()).hexdigest()
run("cc",*flags,"-Wl,--subsystem,windows","-DPAYLOAD_SHA256="+h,"installer/instalar.c",
    "salida/instalar.res","-o","salida/Instalar.exe","-luser32","-lgdi32","-lbcrypt")
assert h.encode() in (out/"Instalar.exe").read_bytes()
print("Compilación terminada en",out)
print("SHA-256 del módulo",h)
