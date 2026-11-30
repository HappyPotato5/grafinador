#ifndef EDITOR_HPP
#define EDITOR_HPP

#include "main_menu_bar.hpp"
#include "grafo.hpp"

namespace inador {


const char * const ESTILOS[] = {"Clásico", "Oscuro", "Claro"};
const ImColor COLORES[]      = {ImColor(141, 167, 190), ImColor(25, 11, 40), ImColor(141, 167, 190)};
const float TAMANO_ORIGINAL_FUENTE = 100.0f;
const float TAMANO_INICIAL_FUENTE = 20.0f;

class Editor {
    static Editor *instancia_;
    MainMenuBar menuBar;
    Grafo grafo;

    float zoom;
    ImVec2 pos;

    std::optional<IdVertice> verticeSeleccionado;
    std::optional<IdArista> aristaSeleccionada;

    int estiloActual;
    ImColor colorFondo_;

    Editor();

    void dibujar_();

    void actualizarEstilo_();
    ImColor getColorFondo_();
    ImColor colorComplementario_();

    ImVec2 virtualAReal_(ImVec2 virtual_);
    ImVec2 realAVirtual_(ImVec2 real);

    float virtualAReal_(float virtual_);
    float realAVirtual_(float real);

    ImVec2 escalarConFuente_(ImVec2 tamano);
    

  public:
    int estiloNuevo;
    float tamanoFuente;

    Editor(Editor &other) = delete;
    Editor &operator=(const Editor &other) = delete;

    static Editor *instancia();

    static void dibujar();

    static void actualizarEstilo();
    static ImColor getColorFondo();
    static ImColor colorComplementario();

    static ImVec2 centro();
    static ImVec2 virtualAReal(ImVec2 virtual_);
    static ImVec2 realAVirtual(ImVec2 real);

    static float virtualAReal(float virtual_);
    static float realAVirtual(float real);

    static ImVec2 escalarConFuente(ImVec2 tamano);
};


}

#endif