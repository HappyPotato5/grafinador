
#define IMGUI_DEFINE_MATH_OPERATORS

#include <cmath>
#include <stdexcept>
#include <algorithm>
#include <numbers>

#include "editor.hpp"
#include "grafo.hpp"

using std::string;
using inador::Grafo;


namespace {
    /// @brief  El lado de un cuadrado inscrito en una circunferencia de radio 1.
    constexpr float SQRT2 = std::numbers::sqrt2;

    const char LETRAS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

    string nuevoNombre(size_t indice) {
        char letra = LETRAS[indice % 26];
        indice /= 26;

        return letra + std::to_string(indice);
    }
}


// ----------------------------------------------------------------------------------------------------
// Private
// ----------------------------------------------------------------------------------------------------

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

void Grafo::addEdge(size_t inicio, size_t fin) {
    Arista aristaNueva = Arista(inicio, fin);
    
    vertices[inicio]->salientes.push_back(fin);
    vertices[fin]->entrantes.push_back(inicio);

    if (aristasVacias.size() > 0) {
        size_t idx = aristasVacias.back();
        aristasVacias.pop_back();
        aristas[idx] = aristaNueva;
    } else {
        aristas.push_back(aristaNueva);
    }
}

void inador::Grafo::removeEdgeFromTable(Arista arista) {
    auto &inicio = vertices[arista.inicio];
    auto &fin = vertices[arista.fin];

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
    auto &a = aristas[arista];

    if (a) {
        removeEdgeFromTable(a.value());
    }

    aristas[arista]= {};
    aristasVacias.push_back(arista);
    if (elementoSeleccionado && !elementoSeleccionado->esVertice) { elementoSeleccionado = {}; }
}

void Grafo::dibujarVertice(ImDrawList *drawList, size_t verticeIdx) {
    if (!vertices[verticeIdx]) { return; }

    const Vertice &vertice = *vertices[verticeIdx];

    auto &tema = Editor::tema();

    ImColor colorBorde = tema.borde;
    ImColor colorRelleno = tema.fill;
    ImColor colorTexto = tema.texto;

    if (elementoSeleccionado && elementoSeleccionado->esVertice && elementoSeleccionado->indice == verticeIdx) {
        colorBorde = tema.borde_selected;
        colorRelleno = tema.fill_selected;
        colorTexto = tema.texto_selected;

    } else if (elementoHover && elementoHover->esVertice && elementoHover->indice == verticeIdx) {
        colorBorde = tema.borde_hover;
        colorRelleno = tema.fill_hover;
        colorTexto = tema.texto_hover;
    }

    drawList->AddCircleFilled(
        Editor::virtualAReal(vertice.pos),
        Editor::virtualAReal(VERTEX_RADIUS),
        colorRelleno
    );
    drawList->AddCircle(
        Editor::virtualAReal(vertice.pos),  
        Editor::virtualAReal(VERTEX_RADIUS),
        colorBorde,
        0,   
        Editor::virtualAReal(VERTEX_BORDER)
    );

    /// Escalar y centrar, usando ImGui::CalcTextSize();

    drawList->AddText({0,0}, colorTexto, vertice.nombre.c_str());
}

void Grafo::dibujarArista(ImDrawList *drawList, size_t aristaIdx) {
    if (!aristas[aristaIdx]) { return; }

    const Arista &arista = *aristas[aristaIdx];
}

std::optional<size_t> Grafo::seleccionarVertice(ImVec2 pos) {
    size_t i = 0;
    for (const auto &vertice : vertices) {
        if (!vertice) { i++; continue; }
        
        auto d = pos - vertice->pos;
        if (std::hypot(d.x, d.y) <= (VERTEX_RADIUS + VERTEX_BORDER)) {
            return i;
        }
        i++;
    }
    return {};
}

std::optional<size_t> Grafo::seleccionarArista(ImVec2 pos) {
    size_t i = 0;
    for (const auto &arista : aristas) {
        if (!arista) { i++; continue; }

        ImVec2 a = vertices[arista->inicio]->pos;
        ImVec2 b = vertices[arista->fin]->pos;

        if (a == b) { i++; continue; }

        ImVec2 ab = b - a;
        ImVec2 ap = pos - a;

        float t = (ab.x*ap.x + ab.y*ap.y) / ab.x*ab.x + ab.y*ab.y;;

        if (t < 0 || t > 1) { i++; continue; }

        ImVec2 d = pos - t*ab;
        float distancia = std::hypot(d.x, d.y);

        if (distancia <= EDGE_STROKE) {
            return i;
        }

        i++;
    }
    return {};
}

// ----------------------------------------------------------------------------------------------------
// Public
// ----------------------------------------------------------------------------------------------------

Grafo::Grafo()
    : vertices(),
      aristas(),
      verticesVacios(),
      aristasVacias(),
      inicio{},
      fin{},
      inicioAristaNueva{},
      elementoSeleccionado{},
      elementoHover{}
{}

void Grafo::dibujar() {
    auto *drawList = ImGui::GetWindowDrawList();

    for (int i = 0; i < vertices.size(); i++) {
        dibujarVertice(drawList, i);
    }

    for (int i = 0; i < aristas.size(); i++) {
        dibujarArista(drawList, i);
    }
}

void Grafo::addVertex(ImVec2 pos) {
    Vertice verticeNuevo = Vertice(pos);

    if (verticesVacios.size() > 0) {
        size_t idx = verticesVacios.back();
        verticesVacios.pop_back();

        vertices[idx] = verticeNuevo;
    } else {
        vertices.push_back(verticeNuevo);
    }
}

bool Grafo::iniciarArista() {
    if (!elementoHover || !elementoHover->esVertice) { 
        inicioAristaNueva = {};
        return false;
    }

    inicioAristaNueva = elementoHover->indice;
    return true;
}

bool Grafo::acabarArista() {
    if (!elementoHover || !elementoHover->esVertice || !inicioAristaNueva || inicioAristaNueva.value() == elementoHover->indice) {
        inicioAristaNueva = {};
        return false;
    }
    addEdge(inicioAristaNueva.value(), elementoHover->indice);

    inicioAristaNueva = {};

    return true;
}

void Grafo::removeVertex() {
    if (!elementoSeleccionado || !elementoSeleccionado->esVertice) { return; }

    size_t vertice = elementoSeleccionado->indice;

    vertices[vertice] = {};
    verticesVacios.push_back(vertice);

    size_t i = 0;
    for (auto &arista : aristas) {
        if (arista) {
            if (arista->inicio == vertice || arista->fin == vertice) {
                removeEdgeUnchecked(i);
            }
        }
        i++;
    }
}

void Grafo::removeEdge() {
    if (!elementoSeleccionado || elementoSeleccionado->esVertice) { return; }

    removeEdgeUnchecked(elementoSeleccionado->indice);
}

bool Grafo::seleccionar(ImVec2 posicion) {
    std::optional<size_t> seleccionado = {};

    if (seleccionado = seleccionarVertice(posicion)) {
        elementoSeleccionado = Elemento{true, seleccionado.value()};
    } else if (seleccionado = seleccionarArista(posicion)) {
        elementoSeleccionado = Elemento{false, seleccionado.value()};
    } else {
        elementoSeleccionado = {};
    }
    return elementoSeleccionado.has_value();
}

bool Grafo::hover(ImVec2 posicion) {
    std::optional<size_t> hover = {};

    if (hover = seleccionarVertice(posicion)) {
        elementoHover = Elemento{true, hover.value()};
    } else if (hover = seleccionarArista(posicion)) {
        elementoHover = Elemento{false, hover.value()};
    } else {
        elementoHover = {};
    }
    return elementoHover.has_value();
}

void inador::Grafo::rutaMasRapida() const {
    throw std::runtime_error("Ruta mas rápida no implementada aún");
}
