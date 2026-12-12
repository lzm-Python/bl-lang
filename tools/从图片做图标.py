# -*- coding: utf-8 -*-
"""把选定的 AI 图裁成图标：去掉多余留白、补圆角、出七个尺寸的 .ico"""
import os, sys, importlib.util
from PIL import Image, ImageDraw, ImageChops

OUT = r"C:\Users\Administrator\Doubao\chats\2026-12-07\new-chat-2"
spec = importlib.util.spec_from_file_location("mk", os.path.join(OUT, "tools", "做图标.py"))
mk = importlib.util.module_from_spec(spec)
spec.loader.exec_module(mk)
SIZES = [16, 24, 32, 48, 64, 128, 256]


def prep(path):
    im = Image.open(path).convert("RGBA")
    # AI 图周围是白底：把非白区域找出来切干净
    rgb = im.convert("RGB")
    mask = rgb.point(lambda v: 0 if v > 242 else 255).convert("L")
    box = mask.getbbox()
    if box:
        im = im.crop(box)
    # 补成正方形
    w, h = im.size
    s = max(w, h)
    sq = Image.new("RGBA", (s, s), (0, 0, 0, 0))
    sq.paste(im, ((s - w) // 2, (s - h) // 2))
    return sq


def frames(sq):
    out = []
    for size in SIZES:
        sm = sq.resize((size, size), Image.LANCZOS)
        mask = Image.new("L", (size, size), 0)
        ImageDraw.Draw(mask).rounded_rectangle(
            [0, 0, size - 1, size - 1], radius=max(2, int(size * 0.22)), fill=255)
        alpha = ImageChops.multiply(sm.getchannel("A"), mask)
        sm.putalpha(alpha)
        out.append(sm)
    return out


src, dst = sys.argv[1], sys.argv[2]
imgs = frames(prep(src))
with open(os.path.join(OUT, dst), "wb") as f:
    f.write(mk.ico_bytes(imgs))
print(dst, os.path.getsize(os.path.join(OUT, dst)), "bytes")
