#ifndef EDITOR_HPP
#define EDITOR_HPP

#include "constantes.hpp"
#include "grafo.hpp"
#include "main_menu_bar.hpp"
#include "paleta.hpp"

namespace inador {

/// @brief El editor.
class Editor {
    /// @brief La única instancia que puede existir del Editor.
    static Editor* instancia_;

    /// @brief La barra de menús y sus ventanas.
    MainMenuBar menuBar;

    /// @brief El grafo que se edita.
    Grafo grafo;

    /// @brief El zoom actual.
    float zoom{1.0F};

    /// @brief La posicion actual.
    ImVec2 pos;

    /// @brief El tema de colores actual.
    TemaColor temaColorActual{TEMA_COLOR_POR_DEFECTO};

    /// @brief El tema de la interfaz actual.
    TemaGui temaGuiActual{(TemaGui)0};

    /// @brief El tiempo que se ha mantenido el click izquierdo.
    float tiempoClick{0.0F};

    /// @brief Si hay o no un vertice seleccionado desde el ultimo click.
    bool verticeSeleccionado{false};

    /// @brief Crea un nuevo editor.
    /// @attention SOLO UNA VEZ.
    Editor();

    /// @brief Dibuja el editor entero.
    ///
    /// Se podria decir que esta es la verdadera función "main" del programa.
    void dibujar_();

    /// @brief Actualiza el estilo actual en base a temaColor nuevo y
    /// temaGuiNuevo.
    void actualizarEstilo_();

    /// @brief Convierte una POSICION virtual, a real.
    /// @param virtual_ La posición virtual.
    /// @return La posición real que le corresponde.
    ImVec2 virtualAReal_(ImVec2 virtual_);

    /// @brief Convierte una POSICION real, a virtual.
    /// @param real La posición real.
    /// @return La posición virtual que le corresponde.
    ImVec2 realAVirtual_(ImVec2 real);

    /// @brief Convierte un escalar virtual, a real.
    /// @param virtual_ El escalar virtual.
    /// @return El escalar real que le corresponde.
    float virtualAReal_(float virtual_) const;

    /// @brief Convierte un escalar real, a virtual.
    /// @param real El escalar real.
    /// @return El escalar virtual que le corresponde.
    float realAVirtual_(float real) const;

    /// @brief Escala el tamaño dado con la misma proporción que se ha escalado
    /// el texto.
    /// @param tamano El tamaño vectorial de un elemento que contiene texto.
    /// @return El vector escalado al tamaño actual del texto.
    ImVec2 escalarConFuente_(ImVec2 tamano);

    /// @brief Escala el tamaño dado con la misma proporción que se ha escalado
    /// el texto.
    /// @param tamano El tamaño escalar de un elemento que contiene texto.
    /// @return El escalar escalado al tamaño actual del texto.
    float escalarConFuente_(float tamano);

    /// @brief Devuelve el tema de color actual.
    /// @return Una referencia a la paleta del tema de color actual.
    const PaletaColores& paleta_() const;

   public:
    /// @brief El nuevo TemaGui que se aplicará tras actualizar el estilo.
    ///
    /// Esta variable está separada de la otra, porque ImGui la modifica
    /// mediante un puntero, de esa forma se controlan cambios impredecibles.
    int temaGuiNuevo{0};

    /// @brief El nuevo TemaColor que se aplicará tras actualizar el estilo.
    ///
    /// Esta variable está separada de la otra, porque ImGui la modifica
    /// mediante un puntero, de esa forma se controlan cambios impredecibles.
    int temaColorNuevo{(int)TEMA_COLOR_POR_DEFECTO};

    /// @brief El tamaño actual de la fuente.
    float tamanoFuente{TAMANO_INICIAL_FUENTE};

    /// @brief La posición virtual actual del ratón.
    ImVec2 posVirtRaton;

    /// NO SE PUEDE COPIAR
    Editor(Editor& other) = delete;

    /// NO SE PUEDE COPIAR
    Editor& operator=(const Editor& other) = delete;

    /// @brief Devuelve la instancia actual del Editor, o la crea si aun no se
    /// ha construido.
    /// @return Un puntero al editor.
    static Editor* instancia();

    /// @brief Dibuja el editor entero.
    static void dibujar();

    /// @brief Actualiza el estilo, estableciendolo a el temaColorNuevo y el
    /// temaGuiNuevo.
    static void actualizarEstilo();

    /// @brief Consulta el tema actual.
    /// @return Una referencia al tema de colores actual.
    static const PaletaColores& tema();

    /// @brief Obtiene el centro de la pantalla en posicion real.
    /// @return El centro de la pantalla en coordenadas reales.
    static ImVec2 centro();

    /// @brief Convierte una POSICION virtual, a real.
    /// @param virtual_ La posición virtual.
    /// @return La posición real que le corresponde.
    static ImVec2 virtualAReal(ImVec2 virtual_);

    /// @brief Convierte una POSICION real, a virtual.
    /// @param real La posición real.
    /// @return La posición virtual que le corresponde.
    static ImVec2 realAVirtual(ImVec2 real);

    /// @brief Convierte un escalar virtual, a real.
    /// @param virtual_ El escalar virtual.
    /// @return El escalar real que le corresponde.
    static float virtualAReal(float virtual_);

    /// @brief Convierte un escalar real, a virtual.
    /// @param real El escalar real.
    /// @return El escalar virtual que le corresponde.
    static float realAVirtual(float real);

    /// @brief Escala el tamaño dado con la misma proporción que se ha escalado
    /// el texto.
    /// @param tamano El tamaño vectorial de un elemento que contiene texto.
    /// @return El vector escalado al tamaño actual del texto.
    static ImVec2 escalarConFuente(ImVec2 tamano);

    /// @brief Escala el tamaño dado con la misma proporción que se ha escalado
    /// el texto.
    /// @param tamano El tamaño escalar de un elemento que contiene texto.
    /// @return El escalar escalado al tamaño actual del texto.
    static float escalarConFuente(float tamano);

    /// @brief Obtiene una referencia al grafo del editor.
    /// @return Una referencia al grafo actual.
    static Grafo& obtenerGrafo();
};

}  // namespace inador

#endif