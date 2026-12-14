"""Advance the dedicated DEV feed only after all release gates and asset verification."""
import base64, hashlib, json, os, pathlib, re, subprocess, sys
repo=os.environ["GH_REPO"]
if repo!="adamboukouri15-oss/NOVA-ENGINE":
    raise SystemExit("Unexpected repository")
package=pathlib.Path(sys.argv[1]); version,commit=sys.argv[2:]
if not re.fullmatch(r"\d{1,5}\.\d{1,5}\.\d{1,5}",version) or not re.fullmatch(r"[a-f0-9]{40}",commit):
    raise SystemExit("Invalid version or commit")
tag=f"dev-v{version}-{commit}"
name=f"NOVA-ENGINE-V{version}-DEV-{commit}.zip"
if package.name!=name: raise SystemExit("Unexpected package name")
data=package.read_bytes(); digest=hashlib.sha256(data).hexdigest()
if not 0<len(data)<=20*1024*1024: raise SystemExit("Package outside limit")
def api(path):
    return json.loads(subprocess.check_output(["gh","api",path],text=True))
release=api(f"repos/{repo}/releases/tags/{tag}")
url=f"https://github.com/{repo}/releases/download/{tag}/{name}"
if release["draft"] or not release["prerelease"] or release["target_commitish"]!=commit:
    raise SystemExit("Not a public DEV release for this commit")
assets=[a for a in release["assets"] if a["name"]==name and a["state"]=="uploaded" and a["browser_download_url"]==url and a["size"]==len(data) and a.get("digest")=="sha256:"+digest]
if len(assets)!=1: raise SystemExit("Published asset metadata mismatch")
feed=f"NOVADEV1\n{version}\n{commit}\n{len(data)}\n{digest}\n"
path=f"repos/{repo}/contents/dev-latest.txt"
old=api(path+"?ref=update-feed")
existing=base64.b64decode(old["content"]).decode("ascii")
lines=existing.splitlines()
if len(lines)!=5 or lines[0]!="NOVADEV1" or not re.fullmatch(r"\d{1,5}\.\d{1,5}\.\d{1,5}",lines[1]):
    raise SystemExit("Existing feed malformed")
def ver(v): return tuple(map(int,v.split(".")))
if ver(lines[1])>ver(version):
    print("A newer feed already exists; not downgrading")
elif ver(lines[1])==ver(version):
    if existing!=feed: raise SystemExit("Same version has different package")
    print("Feed already current")
else:
    subprocess.run(["gh","api","--method","PUT",path,"-f","branch=update-feed","-f",f"sha={old['sha']}","-f",f"message=Advance verified DEV feed to {version}","-f","content="+base64.b64encode(feed.encode("ascii")).decode("ascii")],check=True)
    print("DEV feed advanced")
