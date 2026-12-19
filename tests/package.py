"""Inspect the actual Debian archive and run its scripts only in a disposable fake root."""
from pathlib import Path
from email.parser import Parser
import bz2, gzip, hashlib, io, os, re, subprocess, tarfile, tempfile

root=Path(__file__).resolve().parents[1]
repo=root/"dist/repo"
index=(repo/"Packages").read_bytes()
assert gzip.decompress((repo/"Packages.gz").read_bytes())==index
assert bz2.decompress((repo/"Packages.bz2").read_bytes())==index
release=Parser().parsestr((repo/"Release").read_text())
for key,alg in (("MD5Sum","md5"),("SHA1","sha1"),("SHA256","sha256")):
    rows=release[key].strip().splitlines()
    assert len(rows)==3
    for row in rows:
        digest,length,name=row.split()
        blob=(repo/name).read_bytes()
        assert int(length)==len(blob) and hashlib.new(alg,blob).hexdigest()==digest
fields=Parser().parsestr(index.decode())
deb=repo/fields["Filename"]
assert fields["Architecture"]=="iphoneos-arm" and fields["Package"]=="io.github.yaay.airpods-ios6"
assert deb.stat().st_size==int(fields["Size"])
assert fields["SHA256"]==hashlib.sha256(deb.read_bytes()).hexdigest()
assert subprocess.check_output(["ar","-t",str(deb)]).split()==[b"debian-binary",b"control.tar.gz",b"data.tar.gz"]
def member(name):
    return subprocess.check_output(["ar","-p",str(deb),name])
assert member("debian-binary")==b"2.0\n"

def unpack(name):
    entries={}
    dirs=set()
    with tarfile.open(fileobj=io.BytesIO(member(name)),mode="r:gz") as inp:
        for item in inp:
            path=Path(item.name)
            assert not path.is_absolute() and ".." not in path.parts
            assert item.uid==item.gid==0 and item.mode in (0o755,0o644)
            assert path.parent==Path(".") or path.parent in dirs
            if item.isdir():
                dirs.add(path)
                continue
            assert item.isfile() and str(path) not in entries
            entries[str(path)]=inp.extractfile(item).read()
    return entries

data=unpack("data.tar.gz")
meta=unpack("control.tar.gz")
assert set(meta)=={"control","preinst","postinst","postrm","md5sums"}
assert index.startswith(meta["control"]) and len(data)==12
for path,blob in data.items():
    assert path.startswith(("Library/MobileSubstrate/DynamicLibraries/","Library/PreferenceBundles/RetroPodsSettings.bundle/","Library/PreferenceLoader/Preferences/"))
    assert not any(bad in blob for bad in (b"/Users/",b"PRIVATE KEY",b"usb_known_hosts",b"rpAmber",b"rpGreen",b".rpmov"))
    assert hashlib.md5(blob).hexdigest()+"  "+path in meta["md5sums"].decode()
assert sum(map(len,data.values()))<500_000
assert not any(rel.endswith((".mov",".rpmov",".command",".pklg")) for rel in data)

with tempfile.TemporaryDirectory() as tmp:
    base=Path(tmp)
    bindir=base/"bin"
    bindir.mkdir()
    lib=base/"Library/MobileSubstrate/DynamicLibraries"
    lib.mkdir(parents=True)
    pipe=base/"var/mobile/Library/Logs/BTServer_hci.pklg"
    pipe.parent.mkdir(parents=True)
    (base/"var/lib").mkdir()
    def stub(name,script):
        f=bindir/name
        f.write_text("#!/bin/sh\n"+script+"\n")
        f.chmod(0o755)
    stub("sysctl",'case "$2" in hw.machine) echo "$MODEL";; *) echo "$OSBUILD";; esac')
    stub("openssl",'echo "$DIGEST"')
    stub("chown",':')
    stub("killall",'echo restarted >> restarts')
    def run(action,arg,fail=False,**extra):
        script=meta[action].decode()
        script=re.sub(r'/(Library/MobileSubstrate|Library/Preference|var/|usr/sbin/BTServer)',lambda m:tmp+m[0],script)
        script=script.replace("PATH=/usr/bin","PATH="+str(bindir)+":/usr/bin")
        assert "#!" in script and str(base) in script
        env={"MODEL":"iPad3,4","OSBUILD":"10B329","DIGEST":"3b3610d23efc3b5f7bfe323d960316bf07cd6aff7734718401c4cdf801e969df",**extra}
        result=subprocess.run(["/bin/sh","-c",script,"test",arg],env=env,cwd=base,capture_output=True)
        assert (result.returncode!=0)==fail,(action,arg,result.stderr)
    for values in (dict(MODEL="iPad2,1"),dict(MODEL="iPad2,4"),dict(MODEL="iPad3,7"),dict(MODEL="iPhone3,1"),dict(MODEL="iPhone5,3"),dict(MODEL="iPod4,1"),dict(OSBUILD="10B400"),dict(DIGEST="wrong"),dict(MODEL="iPad3,5",DIGEST="wrong")):
        run("preinst","install",True,**values)
    for model in ("iPad3,5","iPad3,6","iPhone5,1","iPhone5,2"): run("preinst","install",MODEL=model)
    for model in ("iPad3,1","iPad3,3","iPad2,5","iPad2,7","iPhone4,1","iPod5,1"):
        run("preinst","install",MODEL=model,DIGEST="21c2b6734d6d638a508fbc3d2fa88d05a072f9e5b1066447290d4674f397b17c")
    (base/"var/RetroPods").mkdir()
    run("preinst","install",True)
    (base/"var/RetroPods").rmdir()
    (lib/"RetroPods.dylib").symlink_to("unrelated")
    run("preinst","install",True)
    (lib/"RetroPods.dylib").unlink()
    pipe.write_text("unrelated")
    run("preinst","install",True)
    assert pipe.read_text()=="unrelated" and not (base/"restarts").exists()
    pipe.unlink()
    run("preinst","install")
    run("postinst","configure")
    assert pipe.is_fifo() and pipe.stat().st_mode&0o777==0o600
    run("preinst","upgrade")
    run("postrm","upgrade")
    run("postinst","configure")
    assert pipe.is_fifo()
    run("postrm","remove")
    assert not pipe.exists()
    run("postrm","purge")
    run("preinst","install")
    run("postinst","configure")
    pipe.unlink()
    os.mkfifo(pipe)
    run("preinst","upgrade",True)
    run("postrm","remove")
    assert pipe.is_fifo()
print("Verified Debian archive, APT indexes, device checks, collisions, upgrade and removal")
