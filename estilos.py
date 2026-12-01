import re
import matplotlib.pyplot as plt
from matplotlib.patches import Circle
from matplotlib.widgets import Slider

# ── Pega aquí tus estilos tal cual (llaves, comas, espacios y comentarios // se ignoran) ──
STYLES_TEXT = """
// ── MODO CLARO ──
{{#64748B, #3B6FD4, #1D4ED8, #FFFFFF, #E6EEFB, #C7DBFA, #1E293B, #1E3A8A, #172554, #F4F6FA}},
{{#8A7A68, #C2691F, #9A3F0B, #FFFDF8, #FBE9D2, #F5CFA3, #3D2E1F, #7A3208, #5C2406, #F7F3EC}},
{{#5F7A70, #1E8F6B, #0B6B4F, #FFFFFF, #DDF1E9, #B3E2CE, #1F3A30, #0B5A41, #06402E, #EEF5F2}},
{{#7C6FA0, #7C4DDB, #5B21B6, #FFFFFF, #EDE6FB, #D9CCF7, #2E2347, #4C1D95, #3B0F75, #F6F3FA}},
{{#A0707F, #D6336C, #A61E4D, #FFFFFF, #FCE3EC, #F8C2D5, #4A1D2E, #8A1740, #6B0F32, #FAF3F5}},
{{#5A7F8C, #0E8FB0, #0B6580, #FFFFFF, #DCF1F7, #B0DFEC, #17333D, #0B5870, #073F52, #EEF5F8}},

// ── MODO OSCURO ──
{{#5B6B85, #5B9BFF, #8DBBFF, #1E2636, #28354D, #2F4A7A, #E6ECF7, #CFE1FF, #FFFFFF, #12161F}},
{{#8A7A62, #F0A030, #FFC766, #2A2218, #3A2E1C, #5A4220, #F3EBDD, #FFE1A8, #FFF3D6, #17130E}},
{{#4F7A6B, #2FD1A0, #7CF0CC, #16261F, #1F3A2E, #1F5C47, #E3F4EC, #B5F7DF, #E8FFF6, #0E1713}},
{{#75679A, #A78BFA, #C9B6FF, #231C36, #30264D, #4A3A80, #ECE7F8, #DCD0FF, #F4EFFF, #130F1E}},
{{#9A6478, #F472A8, #FFA3C8, #2D1B25, #40242F, #6E2A48, #F6E6EC, #FFD0E3, #FFEAF2, #1A1015}},
{{#6B7280, #22D3EE, #67E8F9, #1F2328, #2A3138, #164E5C, #E5EAEE, #BFF5FC, #E6FCFF, #101316}}
"""

NAMES = ["borde", "borde_hover", "borde_selected",
         "relleno", "relleno_hover", "relleno_selected",
         "texto", "texto_hover", "texto_selected", "fondo"]
NCOL = len(NAMES)

# (título, letra, relleno, borde, texto)
STATES = [("normal",   "A", "relleno",          "borde",          "texto"),
          ("hover",    "B", "relleno_hover",    "borde_hover",    "texto_hover"),
          ("selected", "C", "relleno_selected", "borde_selected", "texto_selected")]


def parse(text):
    text = re.sub(r"//.*", "", text)  # quita comentarios
    hexes = re.findall(r"#([0-9a-fA-F]{6}|[0-9a-fA-F]{3})(?![0-9a-fA-F])", text)
    if not hexes or len(hexes) % NCOL:
        raise ValueError(f"Se esperaban múltiplos de {NCOL} colores, hay {len(hexes)}")
    colors = []
    for h in hexes:
        if len(h) == 3:                      # #abc -> #aabbcc
            h = "".join(c * 2 for c in h)
        colors.append("#" + h.upper())
    return [dict(zip(NAMES, colors[i:i + NCOL])) for i in range(0, len(colors), NCOL)]


def luminance(hex_color):
    def lin(v):
        v /= 255
        return v / 12.92 if v <= 0.03928 else ((v + 0.055) / 1.055) ** 2.4
    r, g, b = (lin(int(hex_color[i:i + 2], 16)) for i in (1, 3, 5))
    return 0.2126 * r + 0.7152 * g + 0.0722 * b


def contrast(a, b):
    la, lb = sorted((luminance(a), luminance(b)), reverse=True)
    return (la + 0.05) / (lb + 0.05)


def caption_color(bg):
    return "black" if luminance(bg) > 0.3 else "white"


styles = parse(STYLES_TEXT)
n = len(styles)

fig, ax = plt.subplots(figsize=(9, 4.5))
plt.subplots_adjust(bottom=0.2)
slider = Slider(fig.add_axes([0.2, 0.06, 0.6, 0.04]), "Estilo", # type: ignore
                0, max(n - 1, 1), valinit=0, valstep=1)


def draw(_=None):
    i = min(int(slider.val), n - 1)
    s = styles[i]
    ax.clear()
    ax.set_facecolor(s["fondo"])
    ax.set_xlim(0, 9)
    ax.set_ylim(0, 4)
    ax.set_aspect("equal")
    ax.set_xticks([])
    ax.set_yticks([])
    cc = caption_color(s["fondo"])

    for k, (title, letter, fill, border, text) in enumerate(STATES):
        x = 1.5 + k * 3
        ax.add_patch(Circle((x, 2), 1.0, facecolor=s[fill],
                            edgecolor=s[border], linewidth=6))
        ax.text(x, 2, letter, ha="center", va="center", color=s[text],
                fontsize=32, weight="bold")
        ax.text(x, 3.35, title, ha="center", color=cc, fontsize=11, weight="bold")
        ratio = contrast(s[text], s[fill])
        ax.text(x, 0.45,
                f"relleno {s[fill]}  borde {s[border]}\n"
                f"texto {s[text]}  contraste {ratio:.1f}:1",
                ha="center", va="center", color=cc, fontsize=8)

    ax.set_title(f"Estilo {i + 1}/{n} — fondo {s['fondo']}")
    fig.canvas.draw_idle()


def on_key(e):
    if e.key in ("right", "left"):
        slider.set_val(max(0, min(n - 1, int(slider.val) + (1 if e.key == "right" else -1))))


slider.on_changed(draw)
fig.canvas.mpl_connect("key_press_event", on_key)
draw()
plt.show()