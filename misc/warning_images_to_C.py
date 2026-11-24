#!/usr/bin/env python
from pathlib import Path

from PIL import Image

MISC = Path(__file__).resolve().parent
ROOT = MISC.parent
OUTPUT = ROOT / "firmware/RAMNV1/Core/Src/ramn_screen_warning_image.c"

SIZE = (240, 204)

IMAGES = [
    ("WarningImageDarkData", MISC / "warning_alert-dark.png"),
    ("WarningImageLightData", MISC / "warning_alert.png"),
]


def encode(path):
    image = Image.open(path).convert("RGB")
    if image.size != SIZE:
        raise SystemExit(f"Expected {path.name} to be {'x'.join(map(str, SIZE))}, got {'x'.join(map(str, image.size))}")

    raw = image.tobytes()
    runs = []
    for index in range(0, len(raw), 3):
        r, g, b = raw[index : index + 3]
        rgb565 = ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)
        if runs and runs[-1][1] == rgb565 and runs[-1][0] < 255:
            runs[-1][0] += 1
        else:
            runs.append([1, rgb565])

    data = bytearray()
    for count, rgb565 in runs:
        data.extend((count, rgb565 & 0xFF, rgb565 >> 8))
    return data


def format_hex(data):
    lines = []
    for index in range(0, len(data), 12):
        values = ", ".join(f"0x{byte:02x}" for byte in data[index : index + 12])
        lines.append(f"  {values},")
    if lines:
        lines[-1] = lines[-1].rstrip(",")
    return "\n".join(lines)


def main():
    output = [
        '// Generated from "warning_alert-dark.png" and "warning_alert.png",',
        "// see ramn_screen_warning_image.h. Do not edit by hand.",
        "",
        '#include "ramn_screen_warning_image.h"',
        "",
    ]

    for name, path in IMAGES:
        output.append(f"static const uint8_t {name}[] = {{")
        output.append(format_hex(encode(path)))
        output.append("};")
        output.append("")

    output.append(
        "const WarningImage_t WarningImageDark = {WarningImageDarkData, (uint32_t)sizeof(WarningImageDarkData)};"
    )
    output.append(
        "const WarningImage_t WarningImageLight = {WarningImageLightData, (uint32_t)sizeof(WarningImageLightData)};"
    )
    output.append("")

    OUTPUT.write_text("\n".join(output), encoding="ascii")
    print(f"Saved {OUTPUT}")


if __name__ == "__main__":
    main()
