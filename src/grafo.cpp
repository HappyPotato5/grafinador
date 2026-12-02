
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
    /// @attention ESCALAR CON FUENTE
    /// @brief El radio de todos los vértices (virtual).
    constexpr float RADIO_VERTICE = 50.0f;

    /// @brief El borde de todos los vértices (virtual).
    constexpr float BORDE_VERTICE = 8.0f;

    /// @brief El ancho de todas las aristas (virtual).
    constexpr float ANCHO_ARISTA = 8.0f;

    /// @brief La escala que se aplica al texto.
    ///
    /// Esto es méramente estético.
    ///
    /// Sirve para hacer que el texto sea más pequeño que el cuadrado de texto del vértice.
    constexpr float ESCALA_TEXTO = 0.8f;


    /// ESCALAR CON FUENTE
    ///
    /// El lado de un cuadrado inscrito en una circunferencia de radio 1 es sqrt(2).
    /// 
    /// Por lo que para una circunferencia de radio RADIO_VERTICE es sqrt(2)*RADIO_VERTICE.
    ///
    /// La escala es una decision estilistica.
    ///
    /// @brief El tamaño de la caja de texto circunscrita en todos los vértices.
    constexpr float TAMANO_TEXTO_VERTICE = std::numbers::sqrt2 * RADIO_VERTICE * ESCALA_TEXTO;

    /// @brief Trivial.
    const char LETRAS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

    /// @brief Crea un nuevo nombre, segun el Índice. Con el formato "[A-Z][0-9]+".
    /// @param indice El índice del vértice nuevo.
    /// @return El nuevo nombre para el vértice.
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

    size_t idx;
    if (aristasVacias.size() > 0) {
        idx = aristasVacias.back();
        aristasVacias.pop_back();
        aristas[idx] = aristaNueva;
    } else {
        idx = aristas.size();
        aristas.push_back(aristaNueva);
    }
    elementoSeleccionado = {false, idx};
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

void Grafo::eliminarVertice() {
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

void Grafo::eliminarArista() {
    if (!elementoSeleccionado || elementoSeleccionado->esVertice) { return; }

    removeEdgeUnchecked(elementoSeleccionado->indice);
}

void Grafo::dibujarVertice(ImDrawList *drawList, size_t verticeIdx) {
    if (!vertices[verticeIdx]) { return; }

    const Vertice &vertice = *vertices[verticeIdx];

    const auto &tema = Editor::tema();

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

    const ImVec2 posReal = Editor::virtualAReal(vertice.pos);

    drawList->AddCircleFilled(
        posReal,
        Editor::virtualAReal(Editor::escalarConFuente(RADIO_VERTICE)),
        colorRelleno
    );
    drawList->AddCircle(
        posReal,  
        Editor::virtualAReal(Editor::escalarConFuente(RADIO_VERTICE)),
        colorBorde,
        0,   
        Editor::virtualAReal(BORDE_VERTICE)
    );

    const ImVec2 tamanoTexto = ImGui::CalcTextSize(vertice.nombre.c_str());

    const float escala = Editor::virtualAReal(Editor::escalarConFuente(TAMANO_TEXTO_VERTICE)) / std::max(tamanoTexto.x, tamanoTexto.y);

    const ImVec2 escalado = tamanoTexto * escala;

    const ImVec2 posicion = Editor::virtualAReal(vertice.pos);

    drawList->AddText(ImGui::GetFont(), escalado.y, posicion - escalado / 2.0f, colorTexto, vertice.nombre.c_str());
}

// TODO: Gestionar el caso cuando hay multiples aristas entre la misma pareja de nodos.
void Grafo::dibujarArista(ImDrawList *drawList, size_t aristaIdx) {
    if (!aristas[aristaIdx]) { return; }

    const Arista &arista = *aristas[aristaIdx];

    ImVec2 inicio = Editor::virtualAReal(vertices[arista.inicio]->pos);
    ImVec2 fin = Editor::virtualAReal(vertices[arista.fin]->pos);

    const auto &tema = Editor::tema();

    ImColor color = tema.borde;
    if (elementoSeleccionado && !elementoSeleccionado->esVertice && elementoSeleccionado->indice == aristaIdx) {
        color = tema.borde_selected;
    } else if (elementoHover && !elementoHover->esVertice && elementoHover->indice == aristaIdx) {
        color = tema.borde_hover;
    }

    drawList->AddLine(inicio, fin, color, Editor::virtualAReal(ANCHO_ARISTA));
}

std::optional<size_t> Grafo::seleccionarVertice() const {
    size_t i = 0;
    for (const auto &vertice : vertices) {
        if (!vertice) { i++; continue; }
        
        auto d = mousePos - vertice->pos;
        if (std::hypot(d.x, d.y) <= (RADIO_VERTICE + BORDE_VERTICE)) {
            return i;
        }
        i++;
    }
    return {};
}

std::optional<size_t> Grafo::seleccionarArista() const {
    size_t i = 0;
    for (const auto &arista : aristas) {
        if (!arista) { i++; continue; }

        ImVec2 a = vertices[arista->inicio]->pos;
        ImVec2 b = vertices[arista->fin]->pos;

        if (a == b) { i++; continue; }

        ImVec2 ab = b - a;
        ImVec2 ap = mousePos - a;

        float t = (ab.x*ap.x + ab.y*ap.y) / (ab.x*ab.x + ab.y*ab.y);

        if (t < 0 || t > 1) { i++; continue; }

        ImVec2 d = mousePos - (a + t*ab);
        float distancia = std::hypot(d.x, d.y);

        if (distancia <= ANCHO_ARISTA) {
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
      elementoHover{},
      mousePos{0,0}
{}

void Grafo::dibujar() {
    auto *drawList = ImGui::GetWindowDrawList();

    for (int i = 0; i < aristas.size(); i++) {
        dibujarArista(drawList, i);
    }

    if (inicioAristaNueva && vertices[*inicioAristaNueva]){
        ImVec2 inicio = Editor::virtualAReal(vertices[*inicioAristaNueva]->pos);
        ImVec2 fin = Editor::virtualAReal(mousePos);

        drawList->AddLine(inicio, fin, Editor::tema().borde, Editor::virtualAReal(ANCHO_ARISTA));
    }

    for (int i = 0; i < vertices.size(); i++) {
        dibujarVertice(drawList, i);
    }
}

void Grafo::addVertex(ImVec2 pos) {
    Vertice verticeNuevo = Vertice(pos);

    size_t idx;
    if (verticesVacios.size() > 0) {
        idx = verticesVacios.back();
        verticesVacios.pop_back();
    } else {
        idx = vertices.size();
        vertices.push_back({});
    }
    verticeNuevo.nombre = nuevoNombre(idx);

    vertices[idx] = verticeNuevo;

    elementoSeleccionado = {true, idx};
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

void inador::Grafo::eliminar() {
    if (!elementoSeleccionado) { return; }

    if (elementoSeleccionado->esVertice) {
        eliminarVertice();
    } else {
        eliminarArista();
    }
}

bool Grafo::hover(ImVec2 posicion) {
    mousePos = posicion;

    if (auto hover = seleccionarVertice()) {
        elementoHover = Elemento{true, hover.value()};
    } else if (hover = seleccionarArista()) {
        elementoHover = Elemento{false, hover.value()};
    } else {
        elementoHover = {};
    }
    return elementoHover.has_value();
}

bool Grafo::seleccionar(ImVec2 posicion) {
    mousePos = posicion;

    if (auto seleccionado = seleccionarVertice()) {
        elementoSeleccionado = Elemento{true, seleccionado.value()};
    } else if (seleccionado = seleccionarArista()) {
        elementoSeleccionado = Elemento{false, seleccionado.value()};
    } else {
        elementoSeleccionado = {};
    }
    elementoHover = elementoSeleccionado;

    return elementoSeleccionado.has_value();
}

void inador::Grafo::mover(ImVec2 delta) {
    if (elementoSeleccionado && elementoSeleccionado->esVertice) {
        vertices[elementoSeleccionado->indice]->pos += delta;
    }
}

void Grafo::rutaMasRapida() const {
    throw std::runtime_error("Ruta mas rápida no implementada aún");
}
