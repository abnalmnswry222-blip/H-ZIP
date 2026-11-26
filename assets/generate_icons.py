"""
H-ZIP Dark Mode Icon Generator (SVG + Multi-size ICO)
Brand: AlHamza Apps
Generates:
  - assets/hzip.svg
  - assets/hzip.ico (16, 24, 32, 48, 64, 128, 256)
  - assets/hzip-archive.ico (16, 24, 32, 48, 64, 128, 256)
  - assets/preview.png (512x512 preview for verification)
"""
from __future__ import annotations

import math
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent


SVG_CONTENT = """<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512" width="512" height="512">
  <defs>
    <!-- Soft outer glow & shadow -->
    <filter id="dropShadow" x="-15%" y="-15%" width="130%" height="140%">
      <feDropShadow dx="0" dy="14" stdDeviation="16" flood-color="#05060A" flood-opacity="0.72"/>
    </filter>
    <filter id="buckleGlow" x="-25%" y="-25%" width="150%" height="150%">
      <feDropShadow dx="0" dy="4" stdDeviation="8" flood-color="#D4AF37" flood-opacity="0.35"/>
    </filter>

    <!-- Book Cover Gradients (Charcoal, Midnight Navy, Matte Black) -->
    <linearGradient id="book1Top" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#3C4257"/>
      <stop offset="55%" stop-color="#292D3D"/>
      <stop offset="100%" stop-color="#1E212E"/>
    </linearGradient>
    <linearGradient id="book1Spine" x1="0%" y1="0%" x2="0%" y2="100%">
      <stop offset="0%" stop-color="#48506A"/>
      <stop offset="100%" stop-color="#222533"/>
    </linearGradient>

    <linearGradient id="book2Top" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#24355C"/>
      <stop offset="55%" stop-color="#182442"/>
      <stop offset="100%" stop-color="#111930"/>
    </linearGradient>
    <linearGradient id="book2Spine" x1="0%" y1="0%" x2="0%" y2="100%">
      <stop offset="0%" stop-color="#2E4578"/>
      <stop offset="100%" stop-color="#121A30"/>
    </linearGradient>

    <linearGradient id="book3Top" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#22242E"/>
      <stop offset="55%" stop-color="#15161D"/>
      <stop offset="100%" stop-color="#0D0E14"/>
    </linearGradient>
    <linearGradient id="book3Spine" x1="0%" y1="0%" x2="0%" y2="100%">
      <stop offset="0%" stop-color="#2B2E3B"/>
      <stop offset="100%" stop-color="#0C0D12"/>
    </linearGradient>

    <!-- Paper Pages -->
    <linearGradient id="pagesGrad" x1="0%" y1="0%" x2="100%" y2="0%">
      <stop offset="0%" stop-color="#9CA8BD"/>
      <stop offset="60%" stop-color="#CFD7E6"/>
      <stop offset="100%" stop-color="#7B879E"/>
    </linearGradient>

    <!-- Dark Metallic Belt -->
    <linearGradient id="beltGrad" x1="0%" y1="0%" x2="100%" y2="0%">
      <stop offset="0%" stop-color="#14161E"/>
      <stop offset="25%" stop-color="#2C3040"/>
      <stop offset="50%" stop-color="#3B4156"/>
      <stop offset="75%" stop-color="#252836"/>
      <stop offset="100%" stop-color="#101218"/>
    </linearGradient>

    <!-- Gold & Silver Glossy Buckle -->
    <linearGradient id="goldRim" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#FFF2B2"/>
      <stop offset="28%" stop-color="#E5BC52"/>
      <stop offset="65%" stop-color="#B88928"/>
      <stop offset="100%" stop-color="#F7DC7E"/>
    </linearGradient>
    <linearGradient id="silverFace" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#2C3142"/>
      <stop offset="50%" stop-color="#1B1E29"/>
      <stop offset="100%" stop-color="#12141C"/>
    </linearGradient>
    <linearGradient id="letterH" x1="0%" y1="0%" x2="0%" y2="100%">
      <stop offset="0%" stop-color="#FFF5C8"/>
      <stop offset="45%" stop-color="#F2CA5E"/>
      <stop offset="100%" stop-color="#C89B32"/>
    </linearGradient>
    <linearGradient id="edgeGlowBlue" x1="0%" y1="0%" x2="100%" y2="0%">
      <stop offset="0%" stop-color="#6B8EFF" stop-opacity="0.85"/>
      <stop offset="100%" stop-color="#95B2FF" stop-opacity="0.25"/>
    </linearGradient>
  </defs>

  <!-- Subtle Dark Ambient Squircle Backdrop -->
  <rect x="24" y="24" width="464" height="464" rx="104" fill="#121216" stroke="#282B3A" stroke-width="4"/>
  <rect x="30" y="30" width="452" height="452" rx="98" fill="none" stroke="#4D6BFF" stroke-opacity="0.16" stroke-width="2"/>

  <g filter="url(#dropShadow)">
    <!-- ========== BOTTOM BOOK (Matte Obsidian Black) ========== -->
    <g transform="translate(0, 198)">
      <!-- Bottom cover shadow -->
      <rect x="74" y="96" width="364" height="110" rx="20" fill="url(#book3Top)" stroke="#383B4A" stroke-width="2.5"/>
      <!-- Pages block -->
      <rect x="96" y="106" width="330" height="84" rx="10" fill="url(#pagesGrad)"/>
      <line x1="108" y1="126" x2="416" y2="126" stroke="#6E798F" stroke-width="2" stroke-opacity="0.45"/>
      <line x1="108" y1="146" x2="416" y2="146" stroke="#6E798F" stroke-width="2" stroke-opacity="0.45"/>
      <line x1="108" y1="166" x2="416" y2="166" stroke="#6E798F" stroke-width="2" stroke-opacity="0.45"/>
      <!-- Top cover plate -->
      <rect x="74" y="88" width="364" height="32" rx="14" fill="url(#book3Top)" stroke="#484C5E" stroke-width="2"/>
      <!-- Left spine cap -->
      <path d="M94,88 h28 v118 h-28 a20,20 0 0 1 -20,-20 v-78 a20,20 0 0 1 20,-20 z" fill="url(#book3Spine)" stroke="#4B5066" stroke-width="2"/>
      <!-- Subtle gold rim accent -->
      <line x1="88" y1="92" x2="424" y2="92" stroke="#D4AF37" stroke-opacity="0.45" stroke-width="2.5"/>
    </g>

    <!-- ========== MIDDLE BOOK (Midnight Navy) ========== -->
    <g transform="translate(0, 102)">
      <rect x="82" y="92" width="348" height="106" rx="19" fill="url(#book2Top)" stroke="#3E5894" stroke-width="2.5"/>
      <rect x="104" y="102" width="314" height="80" rx="10" fill="url(#pagesGrad)"/>
      <line x1="116" y1="122" x2="408" y2="122" stroke="#6E798F" stroke-width="2" stroke-opacity="0.45"/>
      <line x1="116" y1="142" x2="408" y2="142" stroke="#6E798F" stroke-width="2" stroke-opacity="0.45"/>
      <line x1="116" y1="162" x2="408" y2="162" stroke="#6E798F" stroke-width="2" stroke-opacity="0.45"/>
      <rect x="82" y="84" width="348" height="32" rx="14" fill="url(#book2Top)" stroke="#5C85E6" stroke-width="2.2"/>
      <path d="M101,84 h28 v114 h-28 a19,19 0 0 1 -19,-19 v-76 a19,19 0 0 1 19,-19 z" fill="url(#book2Spine)" stroke="#5B85E8" stroke-width="2"/>
      <line x1="96" y1="88" x2="416" y2="88" stroke="url(#edgeGlowBlue)" stroke-width="3"/>
    </g>

    <!-- ========== TOP BOOK (Charcoal Slate) ========== -->
    <g transform="translate(0, 8)">
      <rect x="90" y="88" width="332" height="104" rx="18" fill="url(#book1Top)" stroke="#5A6382" stroke-width="2.5"/>
      <rect x="112" y="98" width="298" height="78" rx="9" fill="url(#pagesGrad)"/>
      <line x1="124" y1="118" x2="400" y2="118" stroke="#6E798F" stroke-width="2" stroke-opacity="0.45"/>
      <line x1="124" y1="138" x2="400" y2="138" stroke="#6E798F" stroke-width="2" stroke-opacity="0.45"/>
      <line x1="124" y1="158" x2="400" y2="158" stroke="#6E798F" stroke-width="2" stroke-opacity="0.45"/>
      <rect x="90" y="80" width="332" height="32" rx="14" fill="url(#book1Top)" stroke="#7F8BB5" stroke-width="2.2"/>
      <path d="M108,80 h28 v112 h-28 a18,18 0 0 1 -18,-18 v-76 a18,18 0 0 1 18,-18 z" fill="url(#book1Spine)" stroke="#8492BD" stroke-width="2"/>
      <line x1="104" y1="84" x2="408" y2="84" stroke="#B7C4E8" stroke-opacity="0.65" stroke-width="2.5"/>
    </g>

    <!-- ========== METALLIC COMPRESSION STRAP / BELT ========== -->
    <rect x="218" y="82" width="76" height="332" rx="12" fill="url(#beltGrad)" stroke="#565E78" stroke-width="2.5"/>
    <!-- Vertical metallic stitch / bevel lines -->
    <line x1="227" y1="92" x2="227" y2="404" stroke="#7A84A6" stroke-opacity="0.45" stroke-width="2"/>
    <line x1="285" y1="92" x2="285" y2="404" stroke="#7A84A6" stroke-opacity="0.45" stroke-width="2"/>

    <!-- ========== GOLD & SILVER BUCKLE WITH BOLD 'H' ========== -->
    <g filter="url(#buckleGlow)">
      <!-- Outer gold-silver frame -->
      <rect x="184" y="182" width="144" height="144" rx="26" fill="url(#goldRim)"/>
      <!-- Inner dark metallic plate -->
      <rect x="195" y="193" width="122" height="122" rx="18" fill="url(#silverFace)" stroke="#5E6682" stroke-width="2"/>
      <!-- Subtle specular highlight on upper half -->
      <path d="M197,211 a16,16 0 0 1 16,-16 h86 a16,16 0 0 1 16,16 v24 c-38,14 -80,14 -118,0 z" fill="#FFFFFF" fill-opacity="0.06"/>
      <!-- Bold Sculpted 'H' -->
      <path d="M222,217 h20 v29 h28 v-29 h20 v74 h-20 v-28 h-28 v28 h-20 z" fill="url(#letterH)" stroke="#755514" stroke-width="1.5" stroke-linejoin="round"/>
    </g>
  </g>
</svg>
"""


def lerp_color(c1: tuple[int, int, int, int], c2: tuple[int, int, int, int], t: float) -> tuple[int, int, int, int]:
    return tuple(int(c1[i] + (c2[i] - c1[i]) * t) for i in range(4))


def draw_vertical_gradient_rect(
    img: Image.Image,
    bbox: tuple[int, int, int, int],
    radius: int,
    top_col: tuple[int, int, int, int],
    bot_col: tuple[int, int, int, int],
    outline: tuple[int, int, int, int] | None = None,
    outline_w: int = 0,
) -> None:
    x0, y0, x1, y1 = bbox
    w, h = x1 - x0, y1 - y0
    grad = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    px = grad.load()
    for y in range(h):
        c = lerp_color(top_col, bot_col, y / max(1, h - 1))
        for x in range(w):
            px[x, y] = c
    mask = Image.new("L", (w, h), 0)
    md = ImageDraw.Draw(mask)
    md.rounded_rectangle([0, 0, w - 1, h - 1], radius=radius, fill=255)
    grad.putalpha(mask)
    img.alpha_composite(grad, (x0, y0))
    if outline and outline_w > 0:
        d = ImageDraw.Draw(img)
        d.rounded_rectangle([x0, y0, x1 - 1, y1 - 1], radius=radius, outline=outline, width=outline_w)


def draw_horizontal_gradient_rect(
    img: Image.Image,
    bbox: tuple[int, int, int, int],
    radius: int,
    stops: list[tuple[float, tuple[int, int, int, int]]],
    outline: tuple[int, int, int, int] | None = None,
    outline_w: int = 0,
) -> None:
    x0, y0, x1, y1 = bbox
    w, h = x1 - x0, y1 - y0
    grad = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    px = grad.load()
    for x in range(w):
        t = x / max(1, w - 1)
        c = stops[-1][1]
        for i in range(len(stops) - 1):
            t0, c0 = stops[i]
            t1, c1 = stops[i + 1]
            if t0 <= t <= t1:
                local_t = (t - t0) / max(1e-6, t1 - t0)
                c = lerp_color(c0, c1, local_t)
                break
        for y in range(h):
            px[x, y] = c
    mask = Image.new("L", (w, h), 0)
    md = ImageDraw.Draw(mask)
    md.rounded_rectangle([0, 0, w - 1, h - 1], radius=radius, fill=255)
    grad.putalpha(mask)
    img.alpha_composite(grad, (x0, y0))
    if outline and outline_w > 0:
        d = ImageDraw.Draw(img)
        d.rounded_rectangle([x0, y0, x1 - 1, y1 - 1], radius=radius, outline=outline, width=outline_w)


def render_main_icon_hi_res(size: int = 1024) -> Image.Image:
    s = size / 512.0
    def sc(v: float) -> int:
        return int(round(v * s))

    canvas = Image.new("RGBA", (size, size), (0, 0, 0, 0))

    # Dark squircle backdrop
    draw_vertical_gradient_rect(
        canvas,
        (sc(24), sc(24), sc(488), sc(488)),
        sc(104),
        (22, 24, 32, 255),
        (13, 14, 19, 255),
        outline=(48, 53, 72, 255),
        outline_w=max(2, sc(4)),
    )
    d = ImageDraw.Draw(canvas)
    d.rounded_rectangle(
        [sc(30), sc(30), sc(482), sc(482)],
        radius=sc(98),
        outline=(77, 107, 255, 45),
        width=max(1, sc(2)),
    )

    # Stacked books layer for drop shadow
    books_layer = Image.new("RGBA", (size, size), (0, 0, 0, 0))

    books = [
        # (y_off, x0, x1, top_c1, top_c2, spine_c1, spine_c2, border_c, glow_c)
        (198, 74, 438, (34, 36, 46, 255), (13, 14, 20, 255), (43, 46, 59, 255), (12, 13, 18, 255), (72, 76, 94, 255), (212, 175, 55, 130)),
        (102, 82, 430, (36, 53, 92, 255), (17, 25, 48, 255), (46, 69, 120, 255), (18, 26, 48, 255), (91, 133, 232, 255), (110, 148, 255, 180)),
        (8, 90, 422, (60, 66, 87, 255), (30, 33, 46, 255), (72, 80, 106, 255), (34, 37, 51, 255), (127, 139, 181, 255), (183, 196, 232, 175)),
    ]

    for y_off, x0, x1, tc1, tc2, sc1, sc2, bc, gc in books:
        by = y_off + 84
        bh = 112
        # Main cover shell
        draw_vertical_gradient_rect(
            books_layer,
            (sc(x0), sc(by), sc(x1), sc(by + bh)),
            sc(18),
            tc1,
            tc2,
            outline=bc,
            outline_w=max(1, sc(2.2)),
        )
        # Paper block
        draw_horizontal_gradient_rect(
            books_layer,
            (sc(x0 + 22), sc(by + 18), sc(x1 - 12), sc(by + bh - 12)),
            sc(9),
            [(0.0, (150, 162, 184, 255)), (0.6, (207, 215, 230, 255)), (1.0, (123, 135, 158, 255))],
        )
        bd = ImageDraw.Draw(books_layer)
        for line_dy in (36, 56, 76):
            bd.line(
                [(sc(x0 + 34), sc(by + line_dy)), (sc(x1 - 22), sc(by + line_dy))],
                fill=(108, 118, 140, 125),
                width=max(1, sc(2)),
            )
        # Top cover lip
        draw_vertical_gradient_rect(
            books_layer,
            (sc(x0), sc(by), sc(x1), sc(by + 32)),
            sc(14),
            tc1,
            tc2,
            outline=bc,
            outline_w=max(1, sc(2)),
        )
        # Spine cap
        draw_vertical_gradient_rect(
            books_layer,
            (sc(x0), sc(by), sc(x0 + 48), sc(by + bh)),
            sc(16),
            sc1,
            sc2,
            outline=bc,
            outline_w=max(1, sc(2)),
        )
        # Glowing top edge highlight
        bd.line([(sc(x0 + 16), sc(by + 4)), (sc(x1 - 16), sc(by + 4))], fill=gc, width=max(1, sc(2.5)))

    # Metallic Compression Strap / Belt
    draw_horizontal_gradient_rect(
        books_layer,
        (sc(218), sc(82), sc(294), sc(414)),
        sc(12),
        [
            (0.0, (20, 22, 30, 255)),
            (0.25, (44, 48, 64, 255)),
            (0.5, (62, 68, 90, 255)),
            (0.75, (37, 40, 54, 255)),
            (1.0, (16, 18, 24, 255)),
        ],
        outline=(86, 94, 120, 255),
        outline_w=max(1, sc(2.5)),
    )
    bd = ImageDraw.Draw(books_layer)
    bd.line([(sc(227), sc(92)), (sc(227), sc(404))], fill=(122, 132, 166, 120), width=max(1, sc(2)))
    bd.line([(sc(285), sc(92)), (sc(285), sc(404))], fill=(122, 132, 166, 120), width=max(1, sc(2)))

    # Shadow behind books
    shadow = books_layer.getchannel("A").point(lambda a: int(a * 0.7))
    shadow_img = Image.new("RGBA", (size, size), (4, 5, 10, 0))
    shadow_img.putalpha(shadow)
    shadow_img = shadow_img.filter(ImageFilter.GaussianBlur(radius=sc(14)))
    canvas.alpha_composite(shadow_img, (0, sc(12)))
    canvas.alpha_composite(books_layer, (0, 0))

    # Buckle golden glow
    glow_layer = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    gd = ImageDraw.Draw(glow_layer)
    gd.rounded_rectangle([sc(182), sc(180), sc(330), sc(328)], radius=sc(28), fill=(212, 175, 55, 90))
    glow_layer = glow_layer.filter(ImageFilter.GaussianBlur(radius=sc(12)))
    canvas.alpha_composite(glow_layer, (0, 0))

    # Buckle outer gold-silver rim
    draw_horizontal_gradient_rect(
        canvas,
        (sc(184), sc(182), sc(328), sc(326)),
        sc(26),
        [
            (0.0, (255, 242, 178, 255)),
            (0.32, (229, 188, 82, 255)),
            (0.68, (184, 137, 40, 255)),
            (1.0, (247, 220, 126, 255)),
        ],
    )
    # Buckle inner dark silver/charcoal plate
    draw_vertical_gradient_rect(
        canvas,
        (sc(195), sc(193), sc(317), sc(315)),
        sc(18),
        (44, 49, 66, 255),
        (18, 20, 28, 255),
        outline=(94, 102, 130, 255),
        outline_w=max(1, sc(2)),
    )

    # Bold sculpted 'H' with gold-silver gradient
    h_layer = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    h_mask = Image.new("L", (size, size), 0)
    hmd = ImageDraw.Draw(h_mask)
    # Left pillar, right pillar, crossbar
    hmd.rounded_rectangle([sc(221), sc(217), sc(242), sc(291)], radius=sc(3), fill=255)
    hmd.rounded_rectangle([sc(270), sc(217), sc(291), sc(291)], radius=sc(3), fill=255)
    hmd.rectangle([sc(238), sc(245), sc(274), sc(263)], fill=255)

    # Fill H gradient
    h_grad = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    hpx = h_grad.load()
    y_top, y_bot = sc(217), sc(291)
    for y in range(y_top, y_bot + 1):
        t = (y - y_top) / max(1, y_bot - y_top)
        if t < 0.45:
            c = lerp_color((255, 247, 205, 255), (242, 202, 94, 255), t / 0.45)
        else:
            c = lerp_color((242, 202, 94, 255), (212, 165, 56, 255), (t - 0.45) / 0.55)
        for x in range(sc(220), sc(292)):
            hpx[x, y] = c
    h_grad.putalpha(h_mask)
    canvas.alpha_composite(h_grad, (0, 0))

    return canvas


def render_archive_icon_hi_res(main_icon: Image.Image, size: int = 1024) -> Image.Image:
    s = size / 512.0
    def sc(v: float) -> int:
        return int(round(v * s))

    canvas = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    # Dark document sheet
    doc_layer = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    draw_vertical_gradient_rect(
        doc_layer,
        (sc(86), sc(32), sc(426), sc(480)),
        sc(32),
        (36, 40, 54, 255),
        (19, 21, 29, 255),
        outline=(84, 94, 125, 255),
        outline_w=max(2, sc(4)),
    )
    # Accent gold header strip
    draw_horizontal_gradient_rect(
        doc_layer,
        (sc(88), sc(34), sc(424), sc(92)),
        sc(28),
        [(0.0, (44, 52, 82, 255)), (0.5, (66, 86, 146, 255)), (1.0, (34, 40, 62, 255))],
    )
    dd = ImageDraw.Draw(doc_layer)
    dd.line([(sc(88), sc(92)), (sc(424), sc(92))], fill=(212, 175, 55, 210), width=max(2, sc(4)))

    # Shadow
    shadow = doc_layer.getchannel("A").point(lambda a: int(a * 0.65))
    sh = Image.new("RGBA", (size, size), (4, 5, 10, 0))
    sh.putalpha(shadow)
    sh = sh.filter(ImageFilter.GaussianBlur(radius=sc(12)))
    canvas.alpha_composite(sh, (0, sc(10)))
    canvas.alpha_composite(doc_layer, (0, 0))

    # Mini main icon centered on sheet
    mini_size = sc(290)
    mini = main_icon.resize((mini_size, mini_size), Image.Resampling.LANCZOS)
    canvas.alpha_composite(mini, ((size - mini_size) // 2, sc(136)))
    return canvas


def save_ico(hi_res: Image.Image, out_path: Path) -> None:
    sizes = [(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)]
    hi_res.save(out_path, format="ICO", sizes=sizes)


def main() -> None:
    (ROOT / "hzip.svg").write_text(SVG_CONTENT, encoding="utf-8")
    main_hi = render_main_icon_hi_res(1024)
    arch_hi = render_archive_icon_hi_res(main_hi, 1024)
    save_ico(main_hi, ROOT / "hzip.ico")
    save_ico(arch_hi, ROOT / "hzip-archive.ico")
    main_hi.resize((512, 512), Image.Resampling.LANCZOS).save(ROOT / "hzip-preview.png")
    print("Generated hzip.svg, hzip.ico, hzip-archive.ico, hzip-preview.png successfully.")


if __name__ == "__main__":
    main()
