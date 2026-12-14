"""Verify the renamed public update feed without redirects or execution."""
import hashlib
import json
import re
import urllib.error
import urllib.request

class NoRedirect(urllib.request.HTTPRedirectHandler):
    def redirect_request(self, req, fp, code, msg, headers, newurl):
        return None

opener = urllib.request.build_opener(NoRedirect())
base = "https://raw.githubusercontent.com/adamboukouri15-oss/"
def read(url, limit):
    with opener.open(url, timeout=30) as response:
        if response.status != 200:
            raise ValueError(f"Unexpected status: {response.status}")
        data = response.read(limit + 1)
        if len(data) > limit:
            raise ValueError("Response exceeds limit")
        return data

def check(repo):
    root = base + repo + "/main/"
    m = json.loads(read(root + "native-latest.json", 16384))
    assert m["product"] == "BIG ENGINE Native", "Legacy protocol product changed"
    assert re.fullmatch(r"[0-9]{1,5}\.[0-9]{1,5}\.[0-9]{1,5}", m["version"])
    assert m["file"] == "BIG_ENGINE_" + m["version"] + ".exe"
    assert type(m["bytes"]) is int and 1024 <= m["bytes"] <= 20971520
    assert re.fullmatch(r"[a-fA-F0-9]{64}", m["sha256"])
    data = read(root + "native-releases/" + m["file"], m["bytes"])
    assert len(data) == m["bytes"]
    assert hashlib.sha256(data).hexdigest() == m["sha256"].lower()
    print(repo, "HTTP 200, manifest and binary SHA-256 verified")

check("NOVA-ENGINE")
try:
    check("BIG-ENGINE")
except (urllib.error.URLError, TimeoutError, ValueError, AssertionError, KeyError) as exc:
    print("Legacy URL compatibility not verified:", exc)
