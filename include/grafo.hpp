#ifndef GRAFO_HPP
#define GRAFO_HPP

#include <vector>
#include <string>
#include <optional>

#include "imgui.h"


namespace inador {


class Grafo;


class IdVertice {
    friend Grafo;
    size_t indice;
    size_t generacion;

    IdVertice(size_t indice, size_t generacion);
};

class IdArista {
    friend Grafo;
    size_t indice;
    size_t generacion;

    IdArista(size_t indice, size_t generacion);
};


class Grafo {
    const float VERTEX_RADIUS = 50.0f;
    const float VERTEX_BORDER = 8.0f;
    const float EDGE_STROKE = 8.0f;

    template <typename T>
    struct Ranura {
        std::optional<T> dato;
        size_t generacion;
    };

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

    std::vector<Ranura<Vertice>> vertices;
    std::vector<Ranura<Arista>> aristas;

    std::vector<size_t> verticesVacios;
    std::vector<size_t> aristasVacias;

    void removeEdgeFromTable(Arista arista);
    void removeEdgeUnchecked(size_t arista);

    void dibujarVertice(ImDrawList *drawList, const Vertice &vertice);
    void dibujarArista(ImDrawList *drawList, const Arista &arista);

  public:
    Grafo();

    void dibujar();

    IdVertice addVertex(ImVec2 pos);
    IdArista addEdge(IdVertice inicio, IdVertice fin);

    void removeVertex(IdVertice vertice);
    void removeEdge(IdArista arista);

    std::optional<IdVertice> seleccionarVertice(ImVec2 pos);
    std::optional<IdArista> seleccionarArista(ImVec2 pos);

    void rutaMasRapida() const;
};


}

#endif
