#ifndef GRAFO_HPP
#define GRAFO_HPP

#include <vector>
#include <string>
#include <optional>

#include "imgui.h"


namespace inador {


/// @brief Un grafo.
class Grafo {
    /// @brief Un vértice.
    struct Vertice {
        ImVec2 pos;
        std::vector<size_t> entrantes;
        std::vector<size_t> salientes;
        std::string nombre;

        Vertice(ImVec2 posicionVirtual);
    };

    /// @brief Una arista.
    struct Arista {
        size_t inicio, fin;
        float peso;

        Arista(size_t inicio, size_t fin);
    };

    /// @brief Un elemento que puede ser una arista o un vertice.
    struct Elemento {
        bool esVertice;
        size_t indice;
    };

    /// @brief El nodo inicio, si hay.
    std::optional<size_t> inicio;

    /// @brief El nodo fin, si hay.
    std::optional<size_t> fin;

    /// @brief El inicio de una nueva arista, si se esta creando una.
    std::optional<size_t> inicioAristaNueva;
    
    /// @brief El elemento seleccionado actualmente, si lo hay.
    std::optional<Elemento> elementoSeleccionado;

    /// @brief El elemento sobre el que se encuentra el ratón en este momento, si lo hay.
    std::optional<Elemento> elementoHover;

    /// @brief Todos los vértices del grafo.
    ///
    /// Cada índice de un vértice, es un índice de esta lista. Ese índice se corresponde a una celda que puede o no contener un vértice.
    ///
    /// Esto se hace para que al eliminar un vértice, no se desplacen el resto y cambien sus índices, invalidando un montón de índices.
    std::vector<std::optional<Vertice>> vertices;

    /// @brief Todas las aristas del grafo.
    ///
    /// Cada índice de una arista, es un índice de esta lista. Ese índice se corresponde a una celda que puede o no contener una arista.
    ///
    /// Esto se hace para que al eliminar una arista, no se desplacen el resto y cambien sus índices, invalidando un montón de índices.
    std::vector<std::optional<Arista>> aristas;

    /// @brief Stack de índices de vértice, que son celdas vacías. Se consumen al añadir un vértice.
    std::vector<size_t> verticesVacios;

    /// @brief Stack de índices de arista, que son celdas vacías. Se consumen al añadir una arista.
    std::vector<size_t> aristasVacias;

    /// @brief La posición (virtual) actual del ratón.
    ImVec2 mousePos;

    /// @brief Crea una nueva arista.
    /// @param inicio El vértice de inicio.
    /// @param fin El vértice de fin.
    void addEdge(size_t inicio, size_t fin);

    /// @brief Quita una arista de las lista de incidencias de sus vértices.
    /// @param arista La arista que eliminar de las listas.
    void removeEdgeFromTable(Arista arista);

    /// @brief Elimina una arista completamente del grafo.
    /// @param arista La arista a eliminar.
    /// @attention No se comprueba si el indice es válido o no.
    void removeEdgeUnchecked(size_t arista);

    /// @brief Elimina el vértice seleccionado.
    ///
    /// Si no hay elemento seleccionado o si no es un vértice, no hace nada.
    void eliminarVertice();

    /// @brief Elimina la arista seleccionada.
    ///
    /// Si no hay elemento seleccionado o si no es una arista, no hace nada.
    void eliminarArista();

    /// @brief Dibuja un vértice.
    /// @param drawList La lista de dibujar.
    /// @param verticeIdx El índice del vértice a dibujar.
    ///
    /// Si el índice es inválido, no hace nada.
    void dibujarVertice(ImDrawList *drawList, size_t verticeIdx);

    /// @brief Dibuja una arista.
    /// @param drawList La lista de dibujar.
    /// @param aristaIdx El índice de la arista.
    ///
    /// Si el índice es inválido, no hace nada.
    void dibujarArista(ImDrawList *drawList, size_t aristaIdx);

    /// @brief Selecciona (y devuelve) un vértice, si es que el ratón se encuentra encima de un vértice.
    /// @return El índice del vértice seleccionado.
    std::optional<size_t> seleccionarVertice() const;

    /// @brief Selecciona (y devuelve) una arista, si es que el ratón se encuentra encima de una arista.
    /// @return El índice de la arista seleccionada.
    std::optional<size_t> seleccionarArista() const;

  public:
    /// @brief Construye un nuevo grafo vacío.
    Grafo();

    /// @brief Dibuja el grafo.
    void dibujar();

    /// @brief Añade un vértice en la posición proporcionada, y lo selecciona.
    /// @attention La posición debe ser virtual.
    /// @param pos la posición virtual en la que crear el vértice.
    void addVertex(ImVec2 pos);

    /// @brief Establece el nodo sobre el que se encuentra el ratón en ese momento como el inicio de una nueva arista.
    /// @return true si se ha empezado una arista, false si no.
    bool iniciarArista();

    /// @brief Establece el nodo sobre el que se encuentra el ratón en ese momento como el fin de una nueva arista.
    /// @return true si se ha creado una arista, false si no.
    bool acabarArista();

    /// @brief Elimina el vértice o arista seleccionados actualmente.
    void eliminar();

    /// @brief Actualiza la posición del ratón almacenada a la proporcionada.
    /// @param pos la nueva posición (virtual) del ratón en este momento.
    /// @attention La posición debe ser virtual.
    /// @return true si el raton se encuentra sobre algún vertice o arista, falso si no.
    bool hover(ImVec2 pos);

    /// @brief Selecciona el elemento sobre el cual se encuentra el ratón en este momento.
    /// @param pos la nueva posición (virtual) del ratón en este momento.
    /// @attention La posición debe ser virtual.
    /// @return true si se ha seleccionado algun vertice o arista, falso si no.
    bool seleccionar(ImVec2 pos);

    /// @brief Si hay un vértice seleccionado, lo mueve el delta especificado.
    void mover(ImVec2 delta);

    /// @brief Dibuja una animación del proceso de busca de la ruta mas rapida de un punto a otro.
    void rutaMasRapida() const;
};


}

#endif
