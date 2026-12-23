"""Check the memory card image against each EE link and the original USB driver."""
from hashlib import sha256
from pathlib import Path


def unpack(data):
	out = bytearray()
	at = 0
	while at < len(data):
		flags = data[at]
		at += 1
		for bit in range(8):
			if at == len(data):
				break
			if flags & (1 << bit):
				word = int.from_bytes(data[at:at+2], "little")
				at += 2
				distance = (word & 4095) + 1
				for _ in range(3 + (word >> 12)):
					out.append(out[-distance])
			else:
				out.append(data[at])
				at += 1
	return out


root = Path("build/card")
card = (root / "patch.bin").read_bytes()
base = (root / "mod-loader.bin").read_bytes()
delta = (root / "links.delta").read_bytes()
start = card.index(base)
end = start + len(base)
assert len(card) == 65536 and start % 64 == 0
assert card[end:end+len(delta)] == delta and end + len(delta) <= 0xa800
for column, layout in enumerate(("opl", "host", "expanded")):
	image = bytearray(base)
	pos = -1
	for entry in delta[48:]:
		pos += (entry >> 4) + 1
		image[pos] = (image[pos] + delta[3 * (entry & 15) + column]) & 255
	assert image == (root / (layout + ".bin")).read_bytes(), layout
	print(layout, "matches")
driver = unpack(card[0xa800:0xa800+22420])
assert len(driver) == 36740
assert sha256(driver).hexdigest() == "317a21d69b5d99ec4593825b63e5ae8c0c55ba4e857d1b0f131da8b29a4f9a54"
print("USB driver matches. Free bytes before driver:", 0xa800 - end - len(delta))
