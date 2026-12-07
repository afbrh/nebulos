# Makes release\wwpc.ico (and wwpc_icon.rgba) from the save icon in a memory card GCI file (Link's face, 32x32 CI8).
# The icon is game data: it is generated at install time and never committed.
# Usage: python pc/tools/make_icon.py <file.gci> <out.ico>
import struct
import sys

from PIL import Image
def rgb5a3(v):
    if v&0x8000:
        r=(v>>10)&31;g=(v>>5)&31;b=v&31
        return (r*255//31,g*255//31,b*255//31,255)
    a=(v>>12)&7;r=(v>>8)&15;g=(v>>4)&15;b=v&15
    return (r*17,g*17,b*17,a*255//7)
def ci8(data,pal,w,h):
    p=[rgb5a3(struct.unpack('>H',pal[i*2:i*2+2])[0]) for i in range(256)]
    img=Image.new('RGBA',(w,h));px=img.load();i=0
    for ty in range(0,h,4):
        for tx in range(0,w,8):
            for y in range(4):
                for x in range(8):
                    px[tx+x,ty+y]=p[data[i]];i+=1
    return img


def main():
    gci, out = sys.argv[1], sys.argv[2]
    data = open(gci, "rb").read()
    header, body = data[:0x40], data[0x40:]
    if header[7] & 3 != 1:
        sys.exit("unexpected banner format")  # the layout below assumes a CI8 banner
    # CI8 banner 96x32 + its palette, then the CI8 icon 32x32 + its palette.
    icon = ci8(body[3584:4608], body[4608:5120], 32, 32)
    # Nearest-neighbor scaling keeps the pixel art sharp at every size Windows asks for.
    sizes = [16, 24, 32, 48, 64, 128, 256]
    big = icon.resize((256, 256), Image.NEAREST)
    big.save(out, format="ICO", sizes=[(s, s) for s in sizes])
    # The same image as raw 64x64 RGBA for the game window / taskbar (read by the game at startup).
    raw = out[: -len(".ico")] + "_icon.rgba" if out.endswith(".ico") else out + ".rgba"
    open(raw, "wb").write(icon.resize((64, 64), Image.NEAREST).convert("RGBA").tobytes())


if __name__ == "__main__":
    main()
