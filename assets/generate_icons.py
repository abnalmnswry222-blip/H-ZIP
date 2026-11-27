"""
H-ZIP Free-Floating 3D Isometric Dark Mode Icon Generator (SVG + Multi-size ICO)
Brand: AlHamza Apps (تطبيقات الحمزه)
- 100% transparent background (no box/frame)
- WinRAR-inspired 3D isometric stacked thick books
- Distinct dark covers (charcoal slate, midnight navy, dark plum/olive) + silver paper edges
- Dark vertical compression belt + glossy metallic gold/silver buckle with sharp bold 'H'
"""
from __future__ import annotations

import math
from pathlib import Path
from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent


def lerp_c(c1: tuple[int, int, int, int], c2: tuple[int, int, int, int], t: float) -> tuple[int, int, int, int]:
    t = max(0.0, min(1.0, t))
    return tuple(int(round(c1[i] + (c2[i] - c1[i]) * t)) for i in range(4))


def poly_gradient(
    img: Image.Image,
    pts: list[tuple[float, float]],
    c_start: tuple[int, int, int, int],
    c_end: tuple[int, int, int, int],
    vec_start: tuple[float, float],
    vec_end: tuple[float, float],
    outline: tuple[int, int, int, int] | None = None,
    outline_w: int = 2,
) -> None:
    xs = [p[0] for p in pts]
    ys = [p[1] for p in pts]
    min_x = max(0, int(math.floor(min(xs))) - 2)
    min_y = max(0, int(math.floor(min(ys))) - 2)
    max_x = min(img.width, int(math.ceil(max(xs))) + 2)
    max_y = min(img.height, int(math.ceil(max(ys))) + 2)
    w, h = max_x - min_x, max_y - min_y
    if w <= 0 or h <= 0:
        return

    local_pts = [(p[0] - min_x, p[1] - min_y) for p in pts]
    mask = Image.new("L", (w, h), 0)
    ImageDraw.Draw(mask).polygon(local_pts, fill=255)

    grad = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    px = grad.load()
    vx = vec_end[0] - vec_start[0]
    vy = vec_end[1] - vec_start[1]
    vlen2 = max(1e-6, vx * vx + vy * vy)

    for y in range(h):
        gy = y + min_y - vec_start[1]
        for x in range(w):
            gx = x + min_x - vec_start[0]
            t = (gx * vx + gy * vy) / vlen2
            px[x, y] = lerp_c(c_start, c_end, t)

    grad.putalpha(mask)
    img.alpha_composite(grad, (min_x, min_y))
    if outline and outline_w > 0:
        d = ImageDraw.Draw(img)
        d.line(pts + [pts[0]], fill=outline, width=outline_w, joint="curve")


def draw_3d_book(
    canvas: Image.Image,
    dx: float,
    dy: float,
    s: float,
    top_c1: tuple[int, int, int, int],
    top_c2: tuple[int, int, int, int],
    spine_c1: tuple[int, int, int, int],
    spine_c2: tuple[int, int, int, int],
    edge_hi: tuple[int, int, int, int],
    draw_top_face: bool = True,
) -> None:
    """
    Draws one isometric 3D thick book in WinRAR-like orientation:
    - Top face (tilted parallelogram)
    - Front-left angled spine/cover face
    - Front-right angled paper pages block + bottom cover lip
    """
    def P(x: float, y: float) -> tuple[float, float]:
        return ((x + dx) * s, (y + dy) * s)

    # Isometric key vertices (in 512x512 virtual space)
    # Book footprint:
    # Back-top corner: (232, 34), Right corner: (448, 128), Front corner: (264, 224), Left corner: (54, 122)
    T_back  = P(236, 34)
    T_right = P(452, 126)
    T_front = P(264, 218)
    T_left  = P(56,  118)

    thick = 78.0
    B_right = P(452, 126 + thick)
    B_front = P(264, 218 + thick)
    B_left  = P(56,  118 + thick)

    # 1. Right-side paper pages block (inset slightly inside covers)
    page_top_f = P(266, 218 + 14)
    page_top_r = P(444, 126 + 14)
    page_bot_r = P(444, 126 + thick - 14)
    page_bot_f = P(266, 218 + thick - 14)

    poly_gradient(
        canvas,
        [page_top_f, page_top_r, page_bot_r, page_bot_f],
        (228, 234, 245, 255),
        (140, 152, 174, 255),
        page_top_f,
        page_bot_r,
    )

    # Subtle page horizontal ridges on right face
    d = ImageDraw.Draw(canvas)
    for frac in (0.28, 0.52, 0.76):
        p1 = (
            page_top_f[0] + (page_bot_f[0] - page_top_f[0]) * frac,
            page_top_f[1] + (page_bot_f[1] - page_top_f[1]) * frac,
        )
        p2 = (
            page_top_r[0] + (page_bot_r[0] - page_top_r[0]) * frac,
            page_top_r[1] + (page_bot_r[1] - page_top_r[1]) * frac,
        )
        d.line([p1, p2], fill=(95, 108, 132, 145), width=max(1, int(round(2.0 * s))))

    # Top & Bottom cover lips over the right paper edge
    lip_top = [T_front, T_right, P(452, 126 + 15), P(264, 218 + 15)]
    poly_gradient(canvas, lip_top, top_c1, top_c2, T_front, T_right, outline=edge_hi, outline_w=max(1, int(round(1.6 * s))))

    lip_bot = [P(264, 218 + thick - 14), P(452, 126 + thick - 14), B_right, B_front]
    poly_gradient(canvas, lip_bot, spine_c2, top_c2, B_front, B_right, outline=(62, 68, 86, 220), outline_w=max(1, int(round(1.4 * s))))

    # 2. Front-left spine/cover face
    spine_pts = [T_left, T_front, B_front, B_left]
    poly_gradient(
        canvas,
        spine_pts,
        spine_c1,
        spine_c2,
        T_left,
        B_front,
        outline=edge_hi,
        outline_w=max(1, int(round(2.0 * s))),
    )
    # Subtle inner spine rib accent
    d.line(
        [P(72, 125 + 18), P(256, 214 + 18)],
        fill=(255, 255, 255, 36),
        width=max(1, int(round(2.0 * s))),
    )

    # 3. Top cover face (visible cleanly on top book, and partially peeking on lower books)
    if draw_top_face:
        poly_gradient(
            canvas,
            [T_back, T_right, T_front, T_left],
            top_c1,
            top_c2,
            T_left,
            T_right,
            outline=edge_hi,
            outline_w=max(1, int(round(2.2 * s))),
        )
        # Subtle specular sheen line along top-left edge
        d.line([T_left, T_front], fill=(225, 235, 255, 110), width=max(1, int(round(2.5 * s))))
        d.line([T_front, T_right], fill=edge_hi, width=max(1, int(round(2.2 * s))))


def render_free_3d_icon(size: int = 1024) -> Image.Image:
    s = size / 512.0
    canvas = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    books = Image.new("RGBA", (size, size), (0, 0, 0, 0))

    # Draw 3 stacked 3D books from bottom to top (free-floating, NO outer box!)
    # Bottom book: Deep Dark Olive-Slate
    draw_3d_book(
        books, dx=0, dy=196, s=s,
        top_c1=(34, 48, 44, 255), top_c2=(16, 24, 22, 255),
        spine_c1=(44, 64, 58, 255), spine_c2=(18, 28, 25, 255),
        edge_hi=(96, 145, 128, 210),
        draw_top_face=True,
    )
    # Middle book: Midnight Cobalt Navy
    draw_3d_book(
        books, dx=0, dy=102, s=s,
        top_c1=(36, 56, 102, 255), top_c2=(17, 27, 54, 255),
        spine_c1=(48, 76, 136, 255), spine_c2=(20, 32, 66, 255),
        edge_hi=(110, 152, 248, 230),
        draw_top_face=True,
    )
    # Top book: Sleek Charcoal Slate
    draw_3d_book(
        books, dx=0, dy=8, s=s,
        top_c1=(72, 80, 104, 255), top_c2=(36, 40, 54, 255),
        spine_c1=(62, 69, 92, 255), spine_c2=(28, 32, 44, 255),
        edge_hi=(168, 184, 224, 240),
        draw_top_face=True,
    )

    # Wrapping 3D Isometric Dark Metallic Compression Belt around the 3 books
    def P(x: float, y: float) -> tuple[float, float]:
        return (x * s, y * s)

    # Belt wraps across top face (from back-left to front-right) and straight down front-left spine!
    # Top strap segment (on top cover of top book)
    top_strap = [P(134, 82), P(314, 1), P(372, 28), P(192, 110)]
    # Wait: compute exact points sitting on top book's parallelogram!
    # Top book: T_back=(236,42), T_right=(452,134), T_front=(264,226), T_left=(56,126)
    # Midpoint on Back-Left edge (t=0.40..0.60):
    def lerp2(a: tuple[float, float], b: tuple[float, float], t: float) -> tuple[float, float]:
        return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t)

    tb, tr, tf, tl = (236.0, 42.0), (452.0, 134.0), (264.0, 226.0), (56.0, 126.0)
    bl_a = lerp2(tl, tf, 0.36)
    bl_b = lerp2(tl, tf, 0.62)
    br_a = lerp2(tb, tr, 0.36)
    br_b = lerp2(tb, tr, 0.62)

    # Top strap segment over top cover
    poly_gradient(
        books,
        [P(*br_a), P(*br_b), P(*bl_b), P(*bl_a)],
        (56, 62, 82, 255),
        (28, 31, 42, 255),
        P(*br_a),
        P(*bl_b),
        outline=(118, 128, 160, 230),
        outline_w=max(1, int(round(2.0 * s))),
    )

    # Vertical front-left strap segment clamping all 3 books (downward by 268 units)
    drop_y = 268.0
    front_strap = [
        P(*bl_a),
        P(*bl_b),
        P(bl_b[0], bl_b[1] + drop_y),
        P(bl_a[0], bl_a[1] + drop_y),
    ]
    poly_gradient(
        books,
        front_strap,
        (46, 51, 68, 255),
        (16, 18, 26, 255),
        P(*bl_a),
        P(*bl_b),
        outline=(104, 114, 146, 240),
        outline_w=max(1, int(round(2.2 * s))),
    )

    # Subtle vertical stitch/bevel lines on front strap
    d = ImageDraw.Draw(books)
    s1_t = lerp2(bl_a, bl_b, 0.14)
    s2_t = lerp2(bl_a, bl_b, 0.86)
    d.line([P(*s1_t), P(s1_t[0], s1_t[1] + drop_y)], fill=(140, 152, 186, 110), width=max(1, int(round(1.6 * s))))
    d.line([P(*s2_t), P(s2_t[0], s2_t[1] + drop_y)], fill=(140, 152, 186, 110), width=max(1, int(round(1.6 * s))))

    # Soft ambient drop shadow under the free-floating 3D books (transparent outside!)
    sh_alpha = books.getchannel("A").point(lambda a: int(a * 0.55))
    sh = Image.new("RGBA", (size, size), (4, 6, 12, 0))
    sh.putalpha(sh_alpha)
    sh = sh.filter(ImageFilter.GaussianBlur(radius=14.0 * s))
    canvas.alpha_composite(sh, (0, int(round(12 * s))))
    canvas.alpha_composite(books, (0, 0))

    # Prominent, crisp metallic Gold-Silver Buckle centered on the front strap with razor-sharp 'H'
    # Positioned slightly angled or clean upright-frontal so 'H' stays ultra-legible at 16x16 & 32x32!
    cx, cy = 176.0, 296.0
    bw, bh = 136.0, 136.0
    x0, y0, x1, y1 = int(round((cx - bw / 2) * s)), int(round((cy - bh / 2) * s)), int(round((cx + bw / 2) * s)), int(round((cy + bh / 2) * s))

    # Buckle warm shadow
    b_glow = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    ImageDraw.Draw(b_glow).rounded_rectangle([x0 - int(4 * s), y0 - int(4 * s), x1 + int(4 * s), y1 + int(4 * s)], radius=int(24 * s), fill=(224, 180, 84, 95))
    b_glow = b_glow.filter(ImageFilter.GaussianBlur(radius=9.0 * s))
    canvas.alpha_composite(b_glow, (0, 0))

    # Outer glossy metallic gold/silver frame
    buckle_rim = Image.new("RGBA", (x1 - x0, y1 - y0), (0, 0, 0, 0))
    rim_px = buckle_rim.load()
    rw, rh = buckle_rim.size
    for y in range(rh):
        for x in range(rw):
            t = (x * 0.65 + y * 0.35) / max(1.0, rw * 0.65 + rh * 0.35)
            if t < 0.35:
                rim_px[x, y] = lerp_c((255, 246, 198, 255), (235, 192, 86, 255), t / 0.35)
            elif t < 0.72:
                rim_px[x, y] = lerp_c((235, 192, 86, 255), (178, 132, 38, 255), (t - 0.35) / 0.37)
            else:
                rim_px[x, y] = lerp_c((178, 132, 38, 255), (248, 224, 140, 255), (t - 0.72) / 0.28)
    rim_mask = Image.new("L", (rw, rh), 0)
    ImageDraw.Draw(rim_mask).rounded_rectangle([0, 0, rw - 1, rh - 1], radius=int(24 * s), fill=255)
    buckle_rim.putalpha(rim_mask)
    canvas.alpha_composite(buckle_rim, (x0, y0))

    # Inner dark brushed steel plate
    pad = int(round(11 * s))
    ix0, iy0, ix1, iy1 = x0 + pad, y0 + pad, x1 - pad, y1 - pad
    iw, ih = ix1 - ix0, iy1 - iy0
    inner_plate = Image.new("RGBA", (iw, ih), (0, 0, 0, 0))
    ipx = inner_plate.load()
    for y in range(ih):
        c = lerp_c((42, 47, 64, 255), (16, 18, 26, 255), y / max(1, ih - 1))
        for x in range(iw):
            ipx[x, y] = c
    imask = Image.new("L", (iw, ih), 0)
    ImageDraw.Draw(imask).rounded_rectangle([0, 0, iw - 1, ih - 1], radius=int(16 * s), fill=255)
    inner_plate.putalpha(imask)
    canvas.alpha_composite(inner_plate, (ix0, iy0))
    ImageDraw.Draw(canvas).rounded_rectangle([ix0, iy0, ix1 - 1, iy1 - 1], radius=int(16 * s), outline=(112, 122, 152, 230), width=max(1, int(round(2 * s))))

    # High-contrast bold 'H' inside buckle
    h_mask = Image.new("L", (size, size), 0)
    hmd = ImageDraw.Draw(h_mask)
    hl = int(round((cx - 34) * s))
    hr = int(round((cx + 34) * s))
    ht = int(round((cy - 36) * s))
    hb = int(round((cy + 36) * s))
    bar_w = int(round(20 * s))
    mid_h = int(round(18 * s))
    hmd.rounded_rectangle([hl, ht, hl + bar_w, hb], radius=int(3 * s), fill=255)
    hmd.rounded_rectangle([hr - bar_w, ht, hr, hb], radius=int(3 * s), fill=255)
    hmd.rectangle([hl + bar_w - 2, int(round(cy * s)) - mid_h // 2, hr - bar_w + 2, int(round(cy * s)) + mid_h // 2], fill=255)

    h_grad = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    hpx = h_grad.load()
    for y in range(ht, hb + 1):
        t = (y - ht) / max(1, hb - ht)
        c = lerp_c((255, 250, 218, 255), (238, 194, 82, 255), t * 1.4 if t < 0.5 else 0.7 + (t - 0.5) * 0.6)
        for x in range(hl, hr + 1):
            hpx[x, y] = c
    h_grad.putalpha(h_mask)
    canvas.alpha_composite(h_grad, (0, 0))

    return canvas


def render_archive_doc_icon(books_hi: Image.Image, size: int = 1024) -> Image.Image:
    """Clean transparent-background dark document icon featuring the free-floating 3D books badge."""
    s = size / 512.0
    canvas = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    doc = Image.new("RGBA", (size, size), (0, 0, 0, 0))

    x0, y0, x1, y1 = int(round(88 * s)), int(round(28 * s)), int(round(424 * s)), int(round(484 * s))
    dw, dh = x1 - x0, y1 - y0
    sheet = Image.new("RGBA", (dw, dh), (0, 0, 0, 0))
    spx = sheet.load()
    for y in range(dh):
        c = lerp_c((38, 43, 58, 255), (18, 20, 28, 255), y / max(1, dh - 1))
        for x in range(dw):
            spx[x, y] = c
    mask = Image.new("L", (dw, dh), 0)
    ImageDraw.Draw(mask).rounded_rectangle([0, 0, dw - 1, dh - 1], radius=int(28 * s), fill=255)
    sheet.putalpha(mask)
    doc.alpha_composite(sheet, (x0, y0))

    dd = ImageDraw.Draw(doc)
    dd.rounded_rectangle([x0, y0, x1 - 1, y1 - 1], radius=int(28 * s), outline=(92, 102, 134, 240), width=max(1, int(round(3.5 * s))))
    dd.line([(x0 + int(18 * s), y0 + int(62 * s)), (x1 - int(18 * s), y0 + int(62 * s))], fill=(224, 180, 84, 220), width=max(1, int(round(4 * s))))

    sh_a = doc.getchannel("A").point(lambda a: int(a * 0.55))
    sh = Image.new("RGBA", (size, size), (4, 6, 12, 0))
    sh.putalpha(sh_a)
    sh = sh.filter(ImageFilter.GaussianBlur(radius=10 * s))
    canvas.alpha_composite(sh, (0, int(10 * s)))
    canvas.alpha_composite(doc, (0, 0))

    mini_w = int(round(300 * s))
    mini = books_hi.resize((mini_w, mini_w), Image.Resampling.LANCZOS)
    canvas.alpha_composite(mini, ((size - mini_w) // 2, int(round(132 * s))))
    return canvas


SVG_CONTENT = """<?xml version="1.0" encoding="UTF-8"?>
<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512" width="512" height="512">
  <defs>
    <filter id="dropShadow" x="-20%" y="-20%" width="140%" height="150%">
      <feDropShadow dx="0" dy="12" stdDeviation="13" flood-color="#04060C" flood-opacity="0.62"/>
    </filter>
    <filter id="buckleGlow" x="-25%" y="-25%" width="150%" height="150%">
      <feDropShadow dx="0" dy="4" stdDeviation="8" flood-color="#E0B454" flood-opacity="0.42"/>
    </filter>
    <linearGradient id="pagesGrad" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#E4EAF5"/>
      <stop offset="100%" stop-color="#8C98AE"/>
    </linearGradient>
    <linearGradient id="book3Top" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#22302C"/><stop offset="100%" stop-color="#101816"/>
    </linearGradient>
    <linearGradient id="book3Spine" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#2C403A"/><stop offset="100%" stop-color="#121C19"/>
    </linearGradient>
    <linearGradient id="book2Top" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#243866"/><stop offset="100%" stop-color="#111B36"/>
    </linearGradient>
    <linearGradient id="book2Spine" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#304C88"/><stop offset="100%" stop-color="#142042"/>
    </linearGradient>
    <linearGradient id="book1Top" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#485068"/><stop offset="100%" stop-color="#242836"/>
    </linearGradient>
    <linearGradient id="book1Spine" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#3E455C"/><stop offset="100%" stop-color="#1C202C"/>
    </linearGradient>
    <linearGradient id="beltGrad" x1="0%" y1="0%" x2="100%" y2="0%">
      <stop offset="0%" stop-color="#2E3344"/><stop offset="50%" stop-color="#3E455C"/><stop offset="100%" stop-color="#12141D"/>
    </linearGradient>
    <linearGradient id="goldRim" x1="0%" y1="0%" x2="100%" y2="100%">
      <stop offset="0%" stop-color="#FFF6C6"/><stop offset="35%" stop-color="#EBC056"/><stop offset="72%" stop-color="#B28426"/><stop offset="100%" stop-color="#F8E08C"/>
    </linearGradient>
    <linearGradient id="steelPlate" x1="0%" y1="0%" x2="0%" y2="100%">
      <stop offset="0%" stop-color="#2A2F40"/><stop offset="100%" stop-color="#10121A"/>
    </linearGradient>
    <linearGradient id="letterH" x1="0%" y1="0%" x2="0%" y2="100%">
      <stop offset="0%" stop-color="#FFFADA"/><stop offset="50%" stop-color="#F2CA5E"/><stop offset="100%" stop-color="#D4A236"/>
    </linearGradient>
  </defs>

  <!-- 100% Transparent Background — Free-floating 3D Isometric Books -->
  <g filter="url(#dropShadow)">
    <!-- Bottom Book (Dark Olive-Slate) -->
    <g transform="translate(0, 196)">
      <polygon points="266,232 444,140 444,190 266,282" fill="url(#pagesGrad)"/>
      <line x1="266" y1="248" x2="444" y2="156" stroke="#5F6C84" stroke-width="2" stroke-opacity="0.55"/>
      <line x1="266" y1="264" x2="444" y2="172" stroke="#5F6C84" stroke-width="2" stroke-opacity="0.55"/>
      <polygon points="264,218 452,126 452,141 264,233" fill="url(#book3Top)" stroke="#609180" stroke-width="1.6"/>
      <polygon points="264,282 452,190 452,204 264,296" fill="url(#book3Spine)" stroke="#48685E" stroke-width="1.4"/>
      <polygon points="56,118 264,218 264,296 56,196" fill="url(#book3Spine)" stroke="#609180" stroke-width="2"/>
      <polygon points="236,34 452,126 264,218 56,118" fill="url(#book3Top)" stroke="#609180" stroke-width="2.2"/>
    </g>

    <!-- Middle Book (Midnight Navy) -->
    <g transform="translate(0, 102)">
      <polygon points="266,232 444,140 444,190 266,282" fill="url(#pagesGrad)"/>
      <line x1="266" y1="248" x2="444" y2="156" stroke="#5F6C84" stroke-width="2" stroke-opacity="0.55"/>
      <line x1="266" y1="264" x2="444" y2="172" stroke="#5F6C84" stroke-width="2" stroke-opacity="0.55"/>
      <polygon points="264,218 452,126 452,141 264,233" fill="url(#book2Top)" stroke="#6E98F8" stroke-width="1.6"/>
      <polygon points="264,282 452,190 452,204 264,296" fill="url(#book2Spine)" stroke="#4C6CC0" stroke-width="1.4"/>
      <polygon points="56,118 264,218 264,296 56,196" fill="url(#book2Spine)" stroke="#6E98F8" stroke-width="2"/>
      <polygon points="236,34 452,126 264,218 56,118" fill="url(#book2Top)" stroke="#6E98F8" stroke-width="2.2"/>
    </g>

    <!-- Top Book (Charcoal Slate) -->
    <g transform="translate(0, 8)">
      <polygon points="266,232 444,140 444,190 266,282" fill="url(#pagesGrad)"/>
      <line x1="266" y1="248" x2="444" y2="156" stroke="#5F6C84" stroke-width="2" stroke-opacity="0.55"/>
      <line x1="266" y1="264" x2="444" y2="172" stroke="#5F6C84" stroke-width="2" stroke-opacity="0.55"/>
      <polygon points="264,218 452,126 452,141 264,233" fill="url(#book1Top)" stroke="#A8B8E0" stroke-width="1.6"/>
      <polygon points="264,282 452,190 452,204 264,296" fill="url(#book1Spine)" stroke="#6E7898" stroke-width="1.4"/>
      <polygon points="56,118 264,218 264,296 56,196" fill="url(#book1Spine)" stroke="#A8B8E0" stroke-width="2"/>
      <polygon points="236,34 452,126 264,218 56,118" fill="url(#book1Top)" stroke="#A8B8E0" stroke-width="2.2"/>
    </g>

    <!-- Wrapping Dark Metallic Belt -->
    <polygon points="313.8,75.1 370.0,99.0 185.0,188.0 130.9,162.0" fill="url(#beltGrad)" stroke="#7680A0" stroke-width="2"/>
    <polygon points="130.9,162.0 185.0,188.0 185.0,456.0 130.9,430.0" fill="url(#beltGrad)" stroke="#687292" stroke-width="2.2"/>
    <line x1="138.5" y1="166" x2="138.5" y2="434" stroke="#8C98BA" stroke-opacity="0.45" stroke-width="1.6"/>
    <line x1="177.4" y1="184" x2="177.4" y2="452" stroke="#8C98BA" stroke-opacity="0.45" stroke-width="1.6"/>

    <!-- Metallic Buckle with Bold 'H' -->
    <g filter="url(#buckleGlow)">
      <rect x="108" y="228" width="136" height="136" rx="24" fill="url(#goldRim)"/>
      <rect x="119" y="239" width="114" height="114" rx="16" fill="url(#steelPlate)" stroke="#707A98" stroke-width="2"/>
      <path d="M142,260 h20 v27 h28 v-27 h20 v72 h-20 v-27 h-28 v27 h-20 z" fill="url(#letterH)"/>
    </g>
  </g>
</svg>
"""


def save_ico(hi_res: Image.Image, out_path: Path) -> None:
    sizes = [(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)]
    hi_res.save(out_path, format="ICO", sizes=sizes)


def main() -> None:
    (ROOT / "hzip.svg").write_text(SVG_CONTENT, encoding="utf-8")
    main_hi = render_free_3d_icon(1024)
    arch_hi = render_archive_doc_icon(main_hi, 1024)
    save_ico(main_hi, ROOT / "hzip.ico")
    save_ico(arch_hi, ROOT / "hzip-archive.ico")
    main_hi.resize((512, 512), Image.Resampling.LANCZOS).save(ROOT / "hzip-preview.png")
    print("Regenerated free-floating 3D isometric Dark Mode icons.")


if __name__ == "__main__":
    main()
