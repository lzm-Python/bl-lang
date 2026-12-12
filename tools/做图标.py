# -*- coding: utf-8 -*-
"""生成 B.L. 两个图标（bl 解释器 / blc 编译器），输出多尺寸 .ico 和预览 PNG。"""
import os, struct, io
from PIL import Image, ImageDraw, ImageFont

OUT = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2"
FONT = r"C:\Windows\Fonts\arialbd.ttf"

BLUE_TOP, BLUE_BOT = (26, 78, 145), (10, 30, 56)
GREEN_TOP, GREEN_BOT = (22, 122, 94), (8, 46, 38)
AMBER = (255, 194, 75)
WHITE = (255, 255, 255)


def rounded_mask(S, r):
    m = Image.new("L", (S, S), 0)
    d = ImageDraw.Draw(m)
    d.rounded_rectangle([0, 0, S - 1, S - 1], radius=r, fill=255)
    return m


def vertical_gradient(S, top, bot):
    g = Image.new("RGB", (1, S))
    for y in range(S):
        t = y / max(S - 1, 1)
        g.putpixel((0, y), tuple(int(top[i] + (bot[i] - top[i]) * t) for i in range(3)))
    return g.resize((S, S), Image.NEAREST)


def draw_icon(size, kind):
    S = size * 4  # 超采样，缩下去边缘才干净
    img = Image.new("RGBA", (S, S), (0, 0, 0, 0))
    bg = vertical_gradient(S, BLUE_TOP if kind == "bl" else GREEN_TOP,
                           BLUE_BOT if kind == "bl" else GREEN_BOT).convert("RGBA")
    img.paste(bg, (0, 0), rounded_mask(S, int(S * 0.22)))

    d = ImageDraw.Draw(img)

    # 字母 B L
    fs = int(S * (0.46 if kind == "blc" else 0.50))
    font = ImageFont.truetype(FONT, fs)
    txt = "BL"
    bbox = d.textbbox((0, 0), txt, font=font)
    tw, th = bbox[2] - bbox[0], bbox[3] - bbox[1]
    shift = S * (0.10 if kind == "blc" else 0.045)
    tx = (S - tw) / 2 - bbox[0] - shift
    ty = (S - th) / 2 - bbox[1] - S * 0.02
    d.text((tx, ty), txt, font=font, fill=WHITE)

    # 右下角标记
    if kind == "bl":
        # 句号：点
        cx, cy = S * 0.765, S * 0.705
        r = S * 0.062
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=AMBER)
    else:
        # 编译：一个箭头，朝右
        pts = [(S * 0.725, S * 0.545), (S * 0.955, S * 0.745), (S * 0.725, S * 0.945)]
        d.polygon(pts, fill=AMBER)

    img = img.resize((size, size), Image.LANCZOS)
    return img


def ico_bytes(imgs):
    """手写 ICO：小尺寸用 BMP，256 用 PNG，兼容性最好。"""
    n = len(imgs)
    head = struct.pack("<HHH", 0, 1, n)
    entries, payload = b"", b""
    offset = 6 + 16 * n
    for im in imgs:
        w, h = im.size
        if w >= 256:
            buf = io.BytesIO()
            im.save(buf, format="PNG")
            data = buf.getvalue()
        else:
            rgba = im.convert("RGBA")
            hdr = struct.pack("<IiiHHIIiiII", 40, w, h * 2, 1, 32, 0, w * h * 4, 0, 0, 0, 0)
            pix = rgba.load()
            body = bytearray()
            for y in range(h - 1, -1, -1):
                for x in range(w):
                    r, g, b, a = pix[x, y]
                    body += bytes((b, g, r, a))
            mask_row = ((w + 31) // 32) * 4
            data = hdr + bytes(body) + b"\x00" * (mask_row * h)
        entries += struct.pack("<BBBBHHII", w % 256, h % 256, 0, 0, 1, 32,
                               len(data), offset)
        offset += len(data)
        payload += data
    return head + entries + payload


if __name__ == "__main__":
    sizes = [16, 24, 32, 48, 64, 128, 256]
    for kind, name in (("bl", "bl"), ("blc", "blc")):
        imgs = [draw_icon(s, kind) for s in sizes]
        path = os.path.join(OUT, name + ".ico")
        with open(path, "wb") as f:
            f.write(ico_bytes(imgs))
        imgs[-1].save(os.path.join(OUT, name + "-预览.png"))
        print(name, os.path.getsize(path), "bytes")
