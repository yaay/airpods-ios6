"""Build a gzip/ustar Debian archive and a flat legacy APT repository using Python 3."""
import bz2
import gzip
import hashlib
import io
from pathlib import Path
import subprocess
import tarfile
from email.parser import Parser
from email.utils import formatdate

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "dist/repo"
EPOCH = 1767225600
LIB = "Library/MobileSubstrate/DynamicLibraries"
BUNDLE = "Library/PreferenceBundles/RetroPodsSettings.bundle"
PREF = "Library/PreferenceLoader/Preferences/RetroPodsSettings.plist"
FILES = {
    LIB+"/RetroPods.dylib": "tweak/build/RetroPods.dylib",
    LIB+"/RetroPods.plist": "tweak/build/RetroPods.plist",
    LIB+"/RetroPodsBT.dylib": "tweak-bt/build/btlog.dylib",
    LIB+"/RetroPodsBT.plist": "tweak-bt/build/btlog.plist",
    LIB+"/RetroPodsBar.dylib": "tweak/build/RetroPodsBar.dylib",
    LIB+"/RetroPodsBar.plist": "tweak/build/RetroPodsBar.plist",
    PREF: "settings/build/RetroPodsSettings.plist",
}
for item in ("Info.plist", "icon.png", "icon@2x.png", "RetroPodsSettings", "_CodeSignature/CodeResources"):
    FILES[BUNDLE+"/"+item]="settings/build/RetroPodsSettings.bundle/"+item


def archive(files):
    stream = io.BytesIO()
    with tarfile.open(fileobj=stream, mode="w", format=tarfile.USTAR_FORMAT) as out:
        directories={parent for key in files for parent in Path(key).parents if str(parent)!="."}
        for path in sorted(directories):
            info=tarfile.TarInfo("./"+str(path)+"/")
            info.type=tarfile.DIRTYPE
            info.mode,info.mtime=0o755,EPOCH
            info.uname=info.gname="root"
            out.addfile(info)
        for name, (blob, mode) in sorted(files.items()):
            info=tarfile.TarInfo("./"+name)
            info.size,info.mode,info.mtime=len(blob),mode,EPOCH
            info.uname=info.gname="root"
            out.addfile(info,io.BytesIO(blob))
    return gzip.compress(stream.getvalue(),mtime=0)


def member(name, data):
    # Short ar names without extensions to the classic Debian format.
    header=f"{name:<16}{EPOCH:<12}{0:<6}{0:<6}{'100644':<8}{len(data):<10}`\n".encode()
    if len(header)!=60: raise ValueError(name)
    return header+data+(b"\n" if len(data)%2 else b"")


def hashes(blob):
    for key,alg in (("MD5Sum","md5"),("SHA1","sha1"),("SHA256","sha256")):
        yield key,hashlib.new(alg,blob).hexdigest()


def build():
    out=OUT
    if any((out/name).exists() for name in ("Release.gpg","InRelease")):
        raise RuntimeError("Build into a fresh dist folder before signing again")
    (out/"debs").mkdir(parents=True,exist_ok=True)
    control=(ROOT/"packaging/control").read_text().rstrip()+"\n"
    fields=Parser().parsestr(control)
    filename="debs/{Package}_{Version}_{Architecture}.deb".format_map(fields)
    data={}
    for name,rel in FILES.items():
        path=ROOT/rel
        if not path.is_file() or path.is_symlink(): raise ValueError(rel)
        blob=path.read_bytes()
        if len(blob)>500_000 or b"/Users/" in blob or b"PRIVATE KEY" in blob:
            raise ValueError("Unexpected content in "+rel)
        executable=name.endswith((".dylib","/RetroPodsSettings"))
        if executable:
            subprocess.run(["codesign","--verify","--strict",str(path)],check=True)
            subprocess.run(["xcrun","lipo","-verify_arch","armv7",str(path)],check=True)
        data[name]=(blob,0o755 if executable else 0o644)
    size=sum((len(b)+1023)//1024 for b,_ in data.values())
    control+=f"Installed-Size: {size}\n"
    meta={"control":(control.encode(),0o644)}
    for name in ("preinst","postinst","postrm"):
        src=ROOT/"packaging"/name
        subprocess.run(["sh","-n",str(src)],check=True)
        meta[name]=(src.read_bytes(),0o755)
    sums="".join(hashlib.md5(b).hexdigest()+"  "+name+"\n" for name,(b,_) in sorted(data.items()))
    meta["md5sums"]=(sums.encode(),0o644)
    deb=(b"!<arch>\n"+member("debian-binary",b"2.0\n")+
         member("control.tar.gz",archive(meta))+member("data.tar.gz",archive(data)))
    (out/filename).write_bytes(deb)
    package=control+f"Filename: {filename}\nSize: {len(deb)}\n"
    for key,value in hashes(deb):
        package+=f"{'MD5sum' if key=='MD5Sum' else key}: {value}\n"
    index=(package+"\n").encode()
    variants={"Packages":index,"Packages.gz":gzip.compress(index,mtime=0),"Packages.bz2":bz2.compress(index)}
    release=("Origin: AirPods for iOS 6\nLabel: AirPods for iOS 6\nSuite: stable\nCodename: airpods-ios6\n"
             "Architectures: iphoneos-arm\nComponents: main\nDescription: Unofficial AirPods tweak for iOS 6.1.3\n"
             f"Date: {formatdate(usegmt=True)}\n")
    for name,blob in variants.items(): (out/name).write_bytes(blob)
    for key,_ in hashes(index):
        release+=key+":\n"
        for name,blob in variants.items():
            release+=f" {dict(hashes(blob))[key]} {len(blob)} {name}\n"
    (out/"Release").write_text(release)
    (out/".nojekyll").touch()
    (out/"index.html").write_bytes((ROOT/"packaging/index.html").read_bytes())
    digest=hashlib.sha256(deb).hexdigest()
    (out.parent/"SHA256SUMS").write_text(f"{digest}  repo/{filename}\n")
    print(filename,digest)


if __name__=="__main__":
    build()
