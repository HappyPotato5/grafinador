#ifndef PALETA_HPP
#define PALETA_HPP

#include <array>

#include "imgui.h"

namespace inador {


enum TemaColor {
    Azul = 0,
    Calido,
    Menta,
    Lavanda,
    Rosa,
    Turquesa,

    AzulOscuro,
    CalidoOscuro,
    MentaOscuro,
    LavandaOscuro,
    RosaOscuro,
    TurquesaOscuro,
};

enum TemaGui {
    Clasico = 0,
    Oscuro,
    Claro
};

extern const char * const NOMBRES_TEMAS_GUI[3];
extern const char * const NOMBRES_TEMAS_COLOR[12];

struct PaletaColores {
    ImColor borde, borde_hover, borde_selected, 
            fill , fill_hover , fill_selected ,
            texto , texto_hover , texto_selected,
            fondo,
            ruta_borde, ruta_fill, ruta_texto;

    PaletaColores(const std::array<const char* const, 13> &hexs);
    
    static const PaletaColores &tema(TemaColor tema);
};


}
#endif