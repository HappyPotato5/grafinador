
#define IMGUI_DEFINE_MATH_OPERATORS

#include <cmath>
#include <stdexcept>
#include <algorithm>

#include "editor.hpp"
#include "grafo.hpp"

using std::string;
using inador::Grafo;
using inador::IdVertice;
using inador::IdArista;



// ----------------------------------------------------------------------------------------------------
// Private
// ----------------------------------------------------------------------------------------------------


IdVertice::IdVertice(size_t indice, size_t generacion) : indice(indice), generacion(generacion) {}
IdArista::IdArista  (size_t indice, size_t generacion) : indice(indice), generacion(generacion) {}

Grafo::Vertice::Vertice(ImVec2 pos) 
    : pos(pos),
      entrantes(),
      salientes(),
      nombre()
{}

inador::Grafo::Arista::Arista(size_t inicio, size_t fin)
    : inicio(inicio),
      fin(fin),
      peso(1.0f)
{}

void inador::Grafo::removeEdgeFromTable(Arista arista) {
    auto &inicio = vertices[arista.inicio].dato;
    auto &fin = vertices[arista.fin].dato;

    if (inicio) {
        auto aEliminar = std::find(inicio->salientes.cbegin(), inicio->salientes.cend(), arista.fin);
        if (aEliminar != inicio->salientes.cend()) {
            inicio->salientes.erase(aEliminar);
        }
    }
    if (fin) {
        auto aEliminar = std::find(fin->entrantes.cbegin(), fin->entrantes.cend(), arista.inicio);
        if (aEliminar != fin->entrantes.cend()) {
            fin->entrantes.erase(aEliminar);
        }
    }
}

void Grafo::removeEdgeUnchecked(size_t arista) {
    auto &a = aristas[arista].dato;

    if (a) {
        removeEdgeFromTable(a.value());
    }

    aristas[arista].dato = {};
    aristas[arista].generacion++;
    aristasVacias.push_back(arista);
}

void Grafo::dibujarVertice(ImDrawList *drawList, const Vertice &vertice) {
    drawList->AddCircle(
        Editor::virtualAReal(vertice.pos),  
        Editor::virtualAReal(VERTEX_RADIUS),
        Editor::colorComplementario(),
        0,   
        Editor::virtualAReal(VERTEX_BORDER)
    );
    ///drawList->addText();
}

void Grafo::dibujarArista(ImDrawList *drawList, const Arista &arista) {

}

// ----------------------------------------------------------------------------------------------------
// Public
// ----------------------------------------------------------------------------------------------------

Grafo::Grafo()
    : vertices(),
      aristas(),
      verticesVacios(),
      aristasVacias()
{}

void Grafo::dibujar() {
    auto *drawList = ImGui::GetWindowDrawList();

    for (const auto &entrada : vertices) {
        if (!entrada.dato) { continue; }

        dibujarVertice(drawList, *entrada.dato);
    }

    for (const auto &entrada : aristas) {
        if (!entrada.dato) { continue; }

        dibujarArista(drawList, *entrada.dato);
    }
}

IdVertice Grafo::addVertex(ImVec2 pos) {
    Vertice verticeNuevo = Vertice(pos);

    size_t idx = 0;
    if (verticesVacios.size() > 0) {
        idx = verticesVacios.back();
        verticesVacios.pop_back();

        vertices[idx].dato = verticeNuevo;
    } else {
        idx = vertices.size();
        vertices.push_back({verticeNuevo, 0});
    }

    return IdVertice(idx, vertices[idx].generacion);
}

IdArista Grafo::addEdge(IdVertice inicio, IdVertice fin) {
    Arista aristaNueva = Arista(inicio.indice, fin.indice);
    
    vertices[inicio.indice].dato->salientes.push_back(fin.indice);
    vertices[fin.indice].dato->entrantes.push_back(inicio.indice);

    size_t idx = 0;
    if (aristasVacias.size() > 0) {
        idx = aristasVacias.back();
        aristasVacias.pop_back();
        aristas[idx].dato = aristaNueva;
    } else {
        idx = aristas.size();
        aristas.push_back({aristaNueva, 0});
    }
    return IdArista(idx, aristas[idx].generacion);
}

void Grafo::removeVertex(IdVertice vertice) {
    if (vertice.generacion != vertices[vertice.indice].generacion) { return; }

    vertices[vertice.indice].dato = {};
    vertices[vertice.indice].generacion++;
    verticesVacios.push_back(vertice.indice);

    size_t i = 0;
    for (auto &arista : aristas) {
        if (arista.dato) {
            auto dato = arista.dato.value();

            if (dato.inicio == vertice.indice || dato.fin == vertice.indice) {
                removeEdgeUnchecked(i);
            }
        }
        i++;
    }
}

void Grafo::removeEdge(IdArista arista) {
    if (arista.generacion != aristas[arista.indice].generacion) { return; }

    removeEdgeUnchecked(arista.indice);
}

std::optional<IdVertice> Grafo::seleccionarVertice(ImVec2 pos) {
    size_t i = 0;
    for (const auto &ranura : vertices) {
        auto vertice = ranura.dato;
        if (!vertice) { i++; continue; }
        
        auto d = pos - vertice->pos;
        if (std::hypot(d.x, d.y) <= (VERTEX_RADIUS + VERTEX_BORDER)) {
            return IdVertice(i, ranura.generacion);
        }
        i++;
    }
    return {};
}

std::optional<IdArista> Grafo::seleccionarArista(ImVec2 pos) {
    size_t i = 0;
    for (const auto &ranura : aristas) {
        auto arista = ranura.dato;
        if (!arista) { i++; continue; }

        ImVec2 a = vertices[arista->inicio].dato->pos;
        ImVec2 b = vertices[arista->fin].dato->pos;

        if (a == b) { i++; continue; }

        ImVec2 ab = b - a;
        ImVec2 ap = pos - a;

        float t = (ab.x*ap.x + ab.y*ap.y) / ab.x*ab.x + ab.y*ab.y;;

        if (t < 0 || t > 1) { i++; continue; }

        ImVec2 d = pos - t*ab;
        float distancia = std::hypot(d.x, d.y);

        if (distancia <= EDGE_STROKE) {
            return IdArista(i, ranura.generacion);
        }

        i++;
    }
    return {};
}

void inador::Grafo::rutaMasRapida() const {
    throw std::runtime_error("Ruta mas rápida no implementada aún");
}
