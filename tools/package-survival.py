"""Package the current NTSC-U builds after make REGION=ntscu and make patch-file."""
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile
import struct

root = Path(__file__).resolve().parents[1]
build = root / "build"
publish = build / "ntscu/publish"
out = build / "survival-v1.0.0"
out.mkdir(exist_ok=True)
modules = ("modmenu", "maploader", "survival")
files = {
	"README.md": (root / "release-survival/README.md").read_bytes(),
	"dl/config/modules.txt": "".join(f"{name} local\n" for name in modules).encode(),
	"dl/mods/utils/mapscan.irx": (build / "mapscan/mapscan.irx").read_bytes(),
}
assert files["dl/mods/utils/mapscan.irx"].startswith(b"\x7fELF")
for name in modules:
	filename = f"{name}.ntscu.bin"
	data = (publish / filename).read_bytes()
	magic, version, region, address, size, memory, init, update, modes, count = struct.unpack_from("<10I", data)
	assert (magic, version, region, address) == (0x4d414c44, 4, 1, 0x000f0000)
	assert size <= memory and size + 40 <= len(data) and modes & 2 and not modes & 512
	files["dl/mods/" + filename] = data

card = (build / "card/patch.bin").read_bytes()
pnach = (publish / "loader.pnach").read_bytes()
assert len(card) == 65536 and pnach.startswith(b"patch=")
for platform, boot, contents in (
	("PS2", "patch.bin", card),
	("PCSX2", "SCUS-97465_9BFBCD42.pnach", b"[DL Mod Loader]\nauthor=Metroynome\n" + pnach),
):
	target = out / f"Mod-Loader-Survival-v1.0.0-{platform}.zip"
	expected = {**files, boot: contents}
	with ZipFile(target, "w", ZIP_DEFLATED) as archive:
		for path, data in expected.items():
			archive.writestr(path, data)
	with ZipFile(target) as archive:
		assert archive.testzip() is None and archive.namelist() == list(expected)
		assert all(archive.read(path) == data for path, data in expected.items())
	print(target.name, target.stat().st_size)
