#include "paleta.hpp"

#include <cstdio>
#include <utility>

using inador::PaletaColores;
using inador::TemaColor;

/// @brief Construye una PaletaColores a partir de una lista de colores.
#define PALETA(...) \
    PaletaColores(  \
        std::array<const char* const, PaletaColores::NUM_COLORES> __VA_ARGS__)

namespace {
/// @brief Paletas disponibles, indexadas por TemaColor.
const PaletaColores PALETAS_COLORES[12] = {
    // ── MODO CLARO ──
    PALETA({"#64748B", "#3B6FD4", "#1D4ED8", "#FFFFFF", "#E6EEFB", "#C7DBFA",
            "#1E293B", "#1E3A8A", "#172554", "#F4F6FA", "#EA580C", "#FFEDD5",
            "#7C2D12"}),
    PALETA({"#8A7A68", "#C2691F", "#9A3F0B", "#FFFDF8", "#FBE9D2", "#F5CFA3",
            "#3D2E1F", "#7A3208", "#5C2406", "#F7F3EC", "#0284C7", "#E0F2FE",
            "#0C4A6E"}),
    PALETA({"#5F7A70", "#1E8F6B", "#0B6B4F", "#FFFFFF", "#DDF1E9", "#B3E2CE",
            "#1F3A30", "#0B5A41", "#06402E", "#EEF5F2", "#C026D3", "#FAE8FF",
            "#701A75"}),
    PALETA({"#7C6FA0", "#7C4DDB", "#5B21B6", "#FFFFFF", "#EDE6FB", "#D9CCF7",
            "#2E2347", "#4C1D95", "#3B0F75", "#F6F3FA", "#D97706", "#FEF3C7",
            "#78350F"}),
    PALETA({"#A0707F", "#D6336C", "#A61E4D", "#FFFFFF", "#FCE3EC", "#F8C2D5",
            "#4A1D2E", "#8A1740", "#6B0F32", "#FAF3F5", "#0D9488", "#CCFBF1",
            "#134E4A"}),
    PALETA({"#5A7F8C", "#0E8FB0", "#0B6580", "#FFFFFF", "#DCF1F7", "#B0DFEC",
            "#17333D", "#0B5870", "#073F52", "#EEF5F8", "#EA580C", "#FFEDD5",
            "#7C2D12"}),

    // ── MODO OSCURO ──
    PALETA({"#5B6B85", "#5B9BFF", "#8DBBFF", "#1E2636", "#28354D", "#2F4A7A",
            "#E6ECF7", "#CFE1FF", "#FFFFFF", "#12161F", "#F59E0B", "#452B0A",
            "#FEF3C7"}),
    PALETA({"#8A7A62", "#F0A030", "#FFC766", "#2A2218", "#3A2E1C", "#5A4220",
            "#F3EBDD", "#FFE1A8", "#FFF3D6", "#17130E", "#38BDF8", "#0C2D48",
            "#E0F2FE"}),
    PALETA({"#4F7A6B", "#2FD1A0", "#7CF0CC", "#16261F", "#1F3A2E", "#1F5C47",
            "#E3F4EC", "#B5F7DF", "#E8FFF6", "#0E1713", "#F472B6", "#4A1936",
            "#FCE7F3"}),
    PALETA({"#75679A", "#A78BFA", "#C9B6FF", "#231C36", "#30264D", "#4A3A80",
            "#ECE7F8", "#DCD0FF", "#F4EFFF", "#130F1E", "#FBBF24", "#423009",
            "#FEF3C7"}),
    PALETA({"#9A6478", "#F472A8", "#FFA3C8", "#2D1B25", "#40242F", "#6E2A48",
            "#F6E6EC", "#FFD0E3", "#FFEAF2", "#1A1015", "#2DD4BF", "#0F3A36",
            "#CCFBF1"}),
    PALETA({"#6B7280", "#22D3EE", "#67E8F9", "#1F2328", "#2A3138", "#164E5C",
            "#E5EAEE", "#BFF5FC", "#E6FCFF", "#101316", "#FB923C", "#43220B",
            "#FFEDD5"}),
};
}  // namespace

PaletaColores::PaletaColores(
    const std::array<const char* const, PaletaColores::NUM_COLORES>& hexs) {
    ImColor colores[NUM_COLORES];

    for (int i = 0; std::cmp_less(i , NUM_COLORES); i++) {
        unsigned char r = 0;
        unsigned char g = 0;
        unsigned char b = 0;

        sscanf(hexs[i], "#%2hhX%2hhX%2hhX", &r, &g, &b);

        colores[i] = ImColor((int)r, (int)g, (int)b);
    }

    borde          = colores[0];
    borde_hover    = colores[1];
    borde_selected = colores[2];
    fill           = colores[3];
    fill_hover     = colores[4];
    // NOLINTBEGIN(readability-magic-numbers)
    fill_selected  = colores[5];
    texto          = colores[6];
    texto_hover    = colores[7];
    texto_selected = colores[8];
    fondo          = colores[9];
    ruta_borde     = colores[10];
    ruta_fill      = colores[11];
    ruta_texto     = colores[12];
    // NOLINTEND(readability-magic-numbers)
}

const PaletaColores& PaletaColores::tema(TemaColor tema) {
    return PALETAS_COLORES[(int)tema];
}
