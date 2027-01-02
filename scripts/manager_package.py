"""Package the tested x86 build and check a clean Manager import in a temporary library."""
import hashlib
import json
from pathlib import Path
import re
import sys
import tempfile
from zipfile import ZipFile, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT.parent / "NFSTR_x360_port_research"
sys.path.insert(0, str(ROOT.parent / "NFSTR-Toolkit"))
from manager.core.importer import import_modules


def build():
    cache = (ROOT / "build/CMakeCache.txt").read_text(encoding="utf8")
    version = re.search(r"CMAKE_PROJECT_VERSION:STATIC=([0-9.]+)", cache)[1]
    name = f"NFSTR-InputFix-{version}"
    asi = ROOT / "build/bin/NFSTR_input.asi"
    stage = PROJECT / "build/mods" / name
    stage.mkdir(parents=True, exist_ok=True)
    archive = stage / (name + "-Manager.zip")
    meta = dict(format=2, id="InputFix", name="InputFix", version=version,
                targets=["pc11", "native-r2"], category="单机玩法", author="ShifterSc",
                description="修复键盘重按失灵和挑战赛返回时误连 Autolog，保留比赛中改键、按键保护及手柄切换。已包含 ChallengeOffline，请停用独立版。\\n"
                            "Fixes dropped keyboard holds and accidental Autolog connections. Includes ChallengeOffline. Disable its standalone copy. Requires an x86 ASI loader. Offline tested.")
    with ZipFile(archive, "w", ZIP_DEFLATED) as z:
        z.writestr("manifest.json", json.dumps(meta, ensure_ascii=False, indent=2))
        z.write(asi, "plugins/NFSTR_input.asi")
        z.write(ROOT / "README.md", "readme.txt")
        if (ROOT / "README.zh-CN.md").is_file():
            z.write(ROOT / "README.zh-CN.md", "readme.zh-CN.txt")
        z.write(ROOT / "build/bin/NFSTR_input.MinHook-LICENSE.txt", "MinHook-LICENSE.txt")
    with tempfile.TemporaryDirectory() as folder:
        library = Path(folder).resolve() / "Modules"
        result = import_modules(library, [archive])
        if result["added"] != ["inputfix"] or result["errors"]:
            raise RuntimeError(result)
        if (library / "InputFix/plugins/NFSTR_input.asi").read_bytes() != asi.read_bytes():
            raise RuntimeError("Unexpected imported plugin")
    target = PROJECT / "dist/mods" / archive.name
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(archive.read_bytes())
    print(target, hashlib.sha256(target.read_bytes()).hexdigest())


if __name__ == "__main__":
    build()
