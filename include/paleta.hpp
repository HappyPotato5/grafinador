#ifndef PALETA_HPP
#define PALETA_HPP

#include <array>

#include "imgui.h"

namespace inador {

/// @brief Temas de color disponibles.
enum TemaColor {
    Azul = 0,  ///< Azul claro.
    Calido,    ///< Calido claro.
    Menta,     ///< Menta claro.
    Lavanda,   ///< Lavanda claro.
    Rosa,      ///< Rosa claro.
    Turquesa,  ///< Turquesa claro.

    AzulOscuro,      ///< Azul oscuro.
    CalidoOscuro,    ///< Calido oscuro.
    MentaOscuro,     ///< Menta oscuro.
    LavandaOscuro,   ///< Lavanda oscuro.
    RosaOscuro,      ///< Rosa oscuro.
    TurquesaOscuro,  ///< Turquesa oscuro.
};

/// @brief Temas de la interfaz disponibles.
enum TemaGui {
    Clasico = 0,  ///< Estilo clásico de ImGui.
    Oscuro,       ///< Estilo oscuro.
    Claro,        ///< Estilo claro.
};

/// @brief Los colores de un tema.
struct PaletaColores {
    /// @brief Borde normal.
    ImColor borde;

    /// @brief Borde con el ratón encima.
    ImColor borde_hover;

    /// @brief Borde seleccionado.
    ImColor borde_selected;

    /// @brief Relleno normal.
    ImColor fill;

    /// @brief Relleno con el ratón encima.
    ImColor fill_hover;

    /// @brief Relleno seleccionado.
    ImColor fill_selected;

    /// @brief Texto normal.
    ImColor texto;

    /// @brief Texto con el ratón encima.
    ImColor texto_hover;

    /// @brief Texto seleccionado.
    ImColor texto_selected;

    /// @brief Fondo del lienzo.
    ImColor fondo;

    /// @brief Borde en la ruta óptima.
    ImColor ruta_borde;

    /// @brief Relleno en la ruta óptima.
    ImColor ruta_fill;

    /// @brief Texto en la ruta óptima.
    ImColor ruta_texto;

    /// @brief Número de colores de una paleta.
    static constexpr size_t NUM_COLORES = 13;

    /// @brief Crea la paleta a partir de NUM_COLORES colores en hexadecimal, en
    /// el orden de los campos.
    PaletaColores(const std::array<const char* const, NUM_COLORES>& hexs);

    /// @brief Devuelve la paleta del tema indicado.
    static const PaletaColores& tema(TemaColor tema);
};

}  // namespace inador
#endif