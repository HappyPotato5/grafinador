#ifndef GRAFO_HPP
#define GRAFO_HPP

#include <vector>
#include <string>
#include <optional>

#include "imgui.h"


namespace inador {


class Grafo;


class Grafo {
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

    ImVec2 mousePos;

    void addEdge(size_t inicio, size_t fin);

    void removeEdgeFromTable(Arista arista);
    void removeEdgeUnchecked(size_t arista);

    void eliminarVertice();
    void eliminarArista();

    void dibujarVertice(ImDrawList *drawList, size_t verticeIdx);
    void dibujarArista(ImDrawList *drawList, size_t aristaIdx);

    std::optional<size_t> seleccionarVertice(ImVec2 posicion);
    std::optional<size_t> seleccionarArista(ImVec2 posicion);

  public:
    Grafo();

    void dibujar();

    void addVertex(ImVec2 pos);
    bool iniciarArista();
    bool acabarArista();

    void eliminar();

    bool seleccionar(ImVec2 pos);
    bool hover(ImVec2 pos);

    void rutaMasRapida() const;
};


}

#endif
