#ifndef GRAFO_HPP
#define GRAFO_HPP

#include <vector>
#include <string>
#include <optional>

#include "imgui.h"


namespace inador {


class Grafo;


class Grafo {
    const float VERTEX_RADIUS = 50.0f;
    const float VERTEX_BORDER = 8.0f;
    const float EDGE_STROKE = 8.0f;

    struct Vertice {
        ImVec2 pos;
        std::vector<size_t> entrantes;
        std::vector<size_t> salientes;
        std::string nombre;

        Vertice(ImVec2 posicionVirtual);
    };

    struct Arista {
        size_t inicio, fin;
        float peso;

        Arista(size_t inicio, size_t fin);
    };

    struct Elemento {
        bool esVertice;
        size_t indice;
    };

    std::optional<size_t> inicio;
    std::optional<size_t> fin;

    std::optional<size_t> inicioAristaNueva;
    
    std::optional<Elemento> elementoSeleccionado;
    std::optional<Elemento> elementoHover;

    std::vector<std::optional<Vertice>> vertices;
    std::vector<std::optional<Arista>> aristas;

    std::vector<size_t> verticesVacios;
    std::vector<size_t> aristasVacias;

    void addEdge(size_t inicio, size_t fin);

    void removeEdgeFromTable(Arista arista);
    void removeEdgeUnchecked(size_t arista);

    void dibujarVertice(ImDrawList *drawList, const Vertice &vertice);
    void dibujarArista(ImDrawList *drawList, const Arista &arista);

    std::optional<size_t> seleccionarVertice(ImVec2 posicion);
    std::optional<size_t> seleccionarArista(ImVec2 posicion);

  public:
    Grafo();

    void dibujar();

    void addVertex(ImVec2 pos);
    bool iniciarArista();
    bool acabarArista();

    void removeVertex();
    void removeEdge();

    bool seleccionar(ImVec2 pos);
    bool hover(ImVec2 pos);

    void rutaMasRapida() const;
};


}

#endif
