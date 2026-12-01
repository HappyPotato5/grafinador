#ifndef EDITOR_HPP
#define EDITOR_HPP

#include "main_menu_bar.hpp"
#include "paleta.hpp"
#include "grafo.hpp"

namespace inador {


constexpr float TAMANO_ORIGINAL_FUENTE = 100.0f;
constexpr float TAMANO_INICIAL_FUENTE = 20.0f;
constexpr TemaColor TEMA_COLOR_POR_DEFECTO = TemaColor::LavandaOscuro;

class Editor {
    static Editor *instancia_;
    MainMenuBar menuBar;
    Grafo grafo;

    float zoom;
    ImVec2 pos;

    TemaColor temaColorActual;
    TemaGui temaGuiActual;


    Editor();

    void dibujar_();

    void actualizarEstilo_();

    ImVec2 virtualAReal_(ImVec2 virtual_);
    ImVec2 realAVirtual_(ImVec2 real);

    float virtualAReal_(float virtual_);
    float realAVirtual_(float real);

    ImVec2 escalarConFuente_(ImVec2 tamano);
    float escalarConFuente_(float tamano);
    
    const PaletaColores &paleta_() const;

  public:
    int temaGuiNuevo;
    int temaColorNuevo;
    float tamanoFuente;
    ImVec2 posVirtRaton;

    Editor(Editor &other) = delete;
    Editor &operator=(const Editor &other) = delete;

    static Editor *instancia();

    static void dibujar();

    static void actualizarEstilo();
    static const PaletaColores &tema();

    static ImVec2 centro();
    static ImVec2 virtualAReal(ImVec2 virtual_);
    static ImVec2 realAVirtual(ImVec2 real);

    static float virtualAReal(float virtual_);
    static float realAVirtual(float real);

    static ImVec2 escalarConFuente(ImVec2 tamano);
    static float escalarConFuente(float tamano);
};


}

#endif