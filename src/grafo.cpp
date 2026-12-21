
#define IMGUI_DEFINE_MATH_OPERATORS

#include "grafo.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iomanip>
#include <limits>
#include <locale>
#include <numbers>
#include <queue>
#include <sstream>

#include "constantes.hpp"
#include "dataset_grafo.hpp"
#include "editor.hpp"

using namespace inador;
using inador::Editor;
using inador::Grafo;
using inador::PaletaColores;
using std::string;

namespace {
/// @brief Formatea un peso numérico de forma compacta (sin ceros decimales
/// innecesarios).
/// @param peso El valor numérico del peso.
/// @return Cadena formateada del peso.
string formatearPeso(float peso) {
    if (peso == 0.0F) {
        peso = 0.0F;
    }
    char buf[TAM_BUFER];
    std::snprintf(buf, sizeof(buf), "%g", peso);
    return {buf};
}

/// @brief Evalúa un punto de una curva de Bézier cuadrática en el parámetro t
/// en [0, 1].
/// @param p0 Punto inicial.
/// @param p1 Punto de control.
/// @param p2 Punto final.
/// @param t Parámetro entre 0 y 1.
/// @return El punto B(t) sobre la curva.
ImVec2 puntoBezier(ImVec2 p0, ImVec2 p1, ImVec2 p2, float t) {
    const float u = 1.0F - t;
    return p0 * (u * u) + p1 * (DOS * u * t) + p2 * (t * t);
}

/// @brief Calcula el vector tangente (sin normalizar) de una curva de Bézier
/// cuadrática en t.
/// @param p0 Punto inicial.
/// @param p1 Punto de control.
/// @param p2 Punto final.
/// @param t Parámetro entre 0 y 1.
/// @return El vector derivada B'(t).
ImVec2 tangenteBezier(ImVec2 p0, ImVec2 p1, ImVec2 p2, float t) {
    return (p1 - p0) * (DOS * (1.0F - t)) + (p2 - p1) * (DOS * t);
}

/// @brief Busca el parámetro t en [0, 1] donde la curva se encuentra a la
/// distancia indicada de p2.
/// @param p0 Punto inicial.
/// @param p1 Punto de control.
/// @param p2 Punto final.
/// @param distanciaObjetivo Distancia deseada respecto a p2.
/// @return El parámetro t aproximado mediante búsqueda binaria.
float parametroADistanciaDeFin(ImVec2 p0, ImVec2 p1, ImVec2 p2,
                               float distanciaObjetivo) {
    float lo = 0.0F;
    float hi = 1.0F;

    for (int iter = 0; iter < ITER_BUSQUEDA; iter++) {
        const float mid = (lo + hi) * 0.5F;
        const ImVec2 d  = puntoBezier(p0, p1, p2, mid) - p2;

        if (std::hypot(d.x, d.y) > distanciaObjetivo) {
            lo = mid;
        } else {
            hi = mid;
        }
    }

    return hi;
}

/// @brief Colores de un elemento (vértice o etiqueta de peso) según su estado.
struct ColoresElemento {
    /// @brief Color del borde.
    ImColor borde;

    /// @brief Color del relleno.
    ImColor fill;

    /// @brief Color del texto.
    ImColor texto;
};

/// @brief Elige los colores según el estado. Prioridad: ruta, seleccionado,
/// hover.
ColoresElemento coloresElemento(const PaletaColores& tema, bool enRuta,
                                bool seleccionado, bool hover) {
    if (enRuta) {
        return {.borde = tema.ruta_borde,
                .fill  = tema.ruta_fill,
                .texto = tema.ruta_texto,};
    }
    if (seleccionado) {
        return {.borde = tema.borde_selected,
                .fill  = tema.fill_selected,
                .texto = tema.texto_selected,};
    }
    if (hover) {
        return {.borde = tema.borde_hover,
                .fill  = tema.fill_hover,
                .texto = tema.texto_hover,};
    }
    return {.borde = tema.borde, .fill = tema.fill, .texto = tema.texto};
}

/// @brief Dibuja una punta de flecha (coordenadas virtuales) con la punta en
/// `punta` y orientada según `dir` (unitario).
void dibujarFlecha(ImDrawList* drawList, ImVec2 punta, ImVec2 dir,
                   ImColor color, float largo, float ancho) {
    const ImVec2 perp = {-dir.y, dir.x};
    const ImVec2 base = punta - dir * largo;

    drawList->AddTriangleFilled(
        Editor::virtualAReal(punta),
        Editor::virtualAReal(base + perp * (ancho * MEDIO)),
        Editor::virtualAReal(base - perp * (ancho * MEDIO)), color);
}

/// @brief Calcula posiciones (virtuales) para n vértices con el algoritmo de
/// Fruchterman-Reingold.
/// @param n El número de vértices.
/// @param pares Las aristas, como pares de índices de vértice.
std::vector<ImVec2> distribuirVertices(
    size_t n, const std::vector<std::pair<size_t, size_t>>& pares) {
    const float k                  = SEPARACION_DISTRIBUCION;
    const float lado               = std::sqrt(static_cast<float>(n)) * k;
    const float temperaturaInicial = lado / 10.0F;

    std::vector<ImVec2> pos(n, ImVec2(0.0F, 0.0F));
    if (n > 1) {
        for (size_t i = 0; i < n; i++) {
            const float angulo = 2.0F * std::numbers::pi_v<float> *
                                 static_cast<float>(i) / static_cast<float>(n);
            pos[i] = ImVec2(std::cos(angulo), std::sin(angulo)) * (lado / DOS);
        }
    }

    std::vector<ImVec2> desplazamiento(n);
    for (int it = 0; it < ITERACIONES && n > 1; it++) {
        const float temperatura =
            temperaturaInicial *
            (1.0F - (static_cast<float>(it) / ITERACIONES));
        std::ranges::fill(desplazamiento, ImVec2(0.0F, 0.0F));

        for (size_t i = 0; i < n; i++) {
            for (size_t j = i + 1; j < n; j++) {
                const ImVec2 delta = pos[i] - pos[j];
                const float d = std::max(std::hypot(delta.x, delta.y), 0.01F);
                const ImVec2 fuerza  = delta * (k * k / (d * d));
                desplazamiento[i]   += fuerza;
                desplazamiento[j]   -= fuerza;
            }
        }

        for (const auto& [vtxA, vtxB] : pares) {
            if (vtxA == vtxB) {
                continue;
            }
            const ImVec2 delta  = pos[vtxA] - pos[vtxB];
            const float d       = std::max(std::hypot(delta.x, delta.y), 0.01F);
            const ImVec2 fuerza = delta * (d / k);
            desplazamiento[vtxA] -= fuerza;
            desplazamiento[vtxB] += fuerza;
        }

        for (size_t i = 0; i < n; i++) {
            const float longitud =
                std::hypot(desplazamiento[i].x, desplazamiento[i].y);
            if (longitud > EPS_LONGITUD) {
                pos[i] += desplazamiento[i] *
                          (std::min(longitud, temperatura) / longitud);
            }
        }
    }
    return pos;
}

/// @brief Crea un nuevo nombre, segun el Índice. Con el formato "[A-Z][0-9]+".
/// @param indice El índice del vértice nuevo.
/// @return El nuevo nombre para el vértice.
string nuevoNombre(size_t indice) {
    char letra  = LETRAS[indice % NUM_LETRAS];
    indice     /= NUM_LETRAS;

    return letra + std::to_string(indice);
}
}  // namespace

// ----------------------------------------------------------------------------------------------------
// Private
// ----------------------------------------------------------------------------------------------------

Grafo::Vertice::Vertice(ImVec2 pos) : pos(pos) {}

Grafo::Arista::Arista(size_t inicio, size_t fin) : inicio(inicio), fin(fin) {}

void Grafo::reiniciar() {
    vertices.clear();
    aristas.clear();
    verticesVacios.clear();
    aristasVacias.clear();
    inicio               = {};
    fin                  = {};
    inicioAristaNueva    = {};
    elementoSeleccionado = {};
    elementoHover        = {};
    aristaEditandoPeso   = {};
    solicitarPopupPeso   = false;
    enfocarInputPeso     = false;
    errorPeso.clear();
}

void Grafo::addEdge(size_t inicio, size_t fin) {
    Arista aristaNueva = Arista(inicio, fin);

    vertices[inicio]->salientes.push_back(fin);
    vertices[fin]->entrantes.push_back(inicio);

    size_t idx;
    if (!aristasVacias.empty()) {
        idx = aristasVacias.back();
        aristasVacias.pop_back();
        aristas[idx] = aristaNueva;
    } else {
        idx = aristas.size();
        aristas.emplace_back(aristaNueva);
    }
    elementoSeleccionado = {.esVertice = false, .indice = idx};
    actualizarRutaSiActiva();
}

void Grafo::removeEdgeFromTable(Arista arista) {
    auto& inicio = vertices[arista.inicio];
    auto& fin    = vertices[arista.fin];

    if (inicio) {
        auto aEliminar = std::find(inicio->salientes.cbegin(),
                                   inicio->salientes.cend(), arista.fin);
        if (aEliminar != inicio->salientes.cend()) {
            inicio->salientes.erase(aEliminar);
        }
    }
    if (fin) {
        auto aEliminar = std::find(fin->entrantes.cbegin(),
                                   fin->entrantes.cend(), arista.inicio);
        if (aEliminar != fin->entrantes.cend()) {
            fin->entrantes.erase(aEliminar);
        }
    }
}

void Grafo::removeEdgeUnchecked(size_t arista) {
    auto& a = aristas[arista];

    if (a) {
        removeEdgeFromTable(a.value());
    }

    aristas[arista] = {};
    aristasVacias.push_back(arista);
    if (elementoSeleccionado && !elementoSeleccionado->esVertice) {
        elementoSeleccionado = {};
    }
    if (aristaEditandoPeso && *aristaEditandoPeso == arista) {
        aristaEditandoPeso = {};
        solicitarPopupPeso = false;
    }
}

void Grafo::eliminarVertice() {
    if (!elementoSeleccionado || !elementoSeleccionado->esVertice) {
        return;
    }

    size_t vertice = elementoSeleccionado->indice;

    vertices[vertice] = {};
    verticesVacios.push_back(vertice);

    if (inicio && *inicio == vertice) {
        inicio = {};
    }
    if (fin && *fin == vertice) {
        fin = {};
    }
    elementoSeleccionado = {};

    size_t i = 0;
    for (auto& arista : aristas) {
        if (arista) {
            if (arista->inicio == vertice || arista->fin == vertice) {
                removeEdgeUnchecked(i);
            }
        }
        i++;
    }
    actualizarRutaSiActiva();
}

void Grafo::eliminarArista() {
    if (!elementoSeleccionado || elementoSeleccionado->esVertice) {
        return;
    }

    removeEdgeUnchecked(elementoSeleccionado->indice);
    actualizarRutaSiActiva();
}

void Grafo::dibujarVertice(ImDrawList* drawList, size_t verticeIdx) {
    if (!vertices[verticeIdx]) {
        return;
    }

    const Vertice& vertice = *vertices[verticeIdx];

    const auto& tema = Editor::tema();

    const bool enRuta       = esVerticeEnRuta(verticeIdx);
    const bool seleccionado = elementoSeleccionado &&
                              elementoSeleccionado->esVertice &&
                              elementoSeleccionado->indice == verticeIdx;
    const bool enHover      = elementoHover && elementoHover->esVertice &&
                              elementoHover->indice == verticeIdx;
    const auto [colorBorde, colorRelleno, colorTexto] =
        coloresElemento(tema, enRuta, seleccionado, enHover);

    const ImVec2 posReal = Editor::virtualAReal(vertice.pos);

    drawList->AddCircleFilled(
        posReal, Editor::virtualAReal(Editor::escalarConFuente(RADIO_VERTICE)),
        colorRelleno);
    drawList->AddCircle(
        posReal, Editor::virtualAReal(Editor::escalarConFuente(RADIO_VERTICE)),
        colorBorde, 0,
        Editor::virtualAReal(enRuta ? BORDE_VERTICE * ESCALA_BORDE_RUTA
                                    : BORDE_VERTICE));

    const ImVec2 tamanoTexto = ImGui::CalcTextSize(vertice.nombre.c_str());

    const float escala =
        Editor::virtualAReal(Editor::escalarConFuente(TAMANO_TEXTO_VERTICE)) /
        std::max(tamanoTexto.x, tamanoTexto.y);

    const ImVec2 escalado = tamanoTexto * escala;

    const ImVec2 posicion = Editor::virtualAReal(vertice.pos);

    drawList->AddText(ImGui::GetFont(), escalado.y, posicion - escalado / DOS,
                      colorTexto, vertice.nombre.c_str());

    const bool esInicio = inicio && *inicio == verticeIdx;
    const bool esFin    = fin && *fin == verticeIdx;

    if (esInicio || esFin) {
        const ImColor colorRol = esInicio ? COLOR_INICIO : COLOR_FIN;
        const char* etiqueta   = esInicio ? "INICIO" : "FIN";

        const float radioReal =
            Editor::virtualAReal(Editor::escalarConFuente(RADIO_VERTICE));
        const float bordeReal = Editor::virtualAReal(BORDE_VERTICE);

        drawList->AddCircle(posReal,
                            radioReal + (bordeReal * ESCALA_ANILLO_ROL),
                            colorRol, 0, bordeReal * ESCALA_GROSOR_ROL);

        const float tamanoFuenteEtiqueta =
            Editor::virtualAReal(Editor::escalarConFuente(TAMANO_ETIQUETA_ROL));
        const ImVec2 tamanoBase = ImGui::CalcTextSize(etiqueta);
        const ImVec2 tamanoEtiqueta =
            tamanoBase * (tamanoFuenteEtiqueta / tamanoBase.y);

        const float padX      = tamanoFuenteEtiqueta * 0.35F;
        const float padY      = tamanoFuenteEtiqueta * 0.15F;
        const ImVec2 posTexto = {posReal.x - (tamanoEtiqueta.x / 2.0F),
                                 posReal.y - radioReal - (bordeReal * 1.8F) -
                                     tamanoEtiqueta.y - padY};

        drawList->AddRectFilled(posTexto - ImVec2(padX, padY),
                                posTexto + tamanoEtiqueta + ImVec2(padX, padY),
                                colorRol, padY * DOS);
        drawList->AddText(ImGui::GetFont(), tamanoFuenteEtiqueta, posTexto,
                          ImColor(1.0F, 1.0F, 1.0F), etiqueta);
    }
}

Grafo::CurvaArista Grafo::calcularCurvaArista(size_t aristaIdx) const {
    const Arista& arista = *aristas[aristaIdx];
    const ImVec2 p0      = vertices[arista.inicio]->pos;
    const ImVec2 p2      = vertices[arista.fin]->pos;
    const ImVec2 medio   = (p0 + p2) * 0.5F;

    const size_t uMin = std::min(arista.inicio, arista.fin);
    const size_t uMax = std::max(arista.inicio, arista.fin);

    size_t orden = 0;
    size_t total = 0;

    for (size_t i = 0; i < aristas.size(); i++) {
        if (!aristas[i]) {
            continue;
        }

        const size_t aMin = std::min(aristas[i]->inicio, aristas[i]->fin);
        const size_t aMax = std::max(aristas[i]->inicio, aristas[i]->fin);

        if (aMin == uMin && aMax == uMax) {
            if (i < aristaIdx) {
                orden++;
            }
            total++;
        }
    }

    if (total <= 1) {
        return {.p0 = p0, .p1 = medio, .p2 = p2, .esCurva = false};
    }

    const ImVec2 canon   = vertices[uMax]->pos - vertices[uMin]->pos;
    const float longitud = std::hypot(canon.x, canon.y);
    if (longitud < EPS_DIST) {
        return {.p0 = p0, .p1 = medio, .p2 = p2, .esCurva = false};
    }

    const ImVec2 normal = {-canon.y / longitud, canon.x / longitud};
    const float desplazamiento =
        (static_cast<float>(orden) - (static_cast<float>(total - 1) * 0.5F)) *
        Editor::escalarConFuente(SEPARACION_ARISTAS);
    const bool esCurva = std::abs(desplazamiento) > 1e-3F;

    return {.p0      = p0,
            .p1      = medio + normal * desplazamiento,
            .p2      = p2,
            .esCurva = esCurva,};
}

Grafo::Bucle Grafo::calcularBucle(size_t aristaIdx) const {
    const size_t v = aristas[aristaIdx]->inicio;

    size_t orden = 0;
    for (size_t i = 0; i < aristaIdx; i++) {
        if (aristas[i] && aristas[i]->inicio == v && aristas[i]->fin == v) {
            orden++;
        }
    }
    const float n = static_cast<float>(orden);

    // El bucle es una circunferencia que pasa por dos puntos del borde del
    // vértice, simétricos respecto a la dirección base.
    const float radioVertice = Editor::escalarConFuente(RADIO_VERTICE);
    const float semiangulo =
        SEMIANGULO_BUCLE + (n * INCREMENTO_SEMIANGULO_BUCLE);
    const float semicuerda = radioVertice * std::sin(semiangulo);
    const float radio =
        radioVertice * (FACTOR_RADIO_BUCLE + (n * FACTOR_PASO_BUCLE));
    const float altura =
        std::sqrt(std::max((radio * radio) - (semicuerda * semicuerda), 0.0F));

    const ImVec2 dir = {std::cos(ANGULO_BASE_BUCLE),
                        std::sin(ANGULO_BASE_BUCLE)};
    const ImVec2 centro =
        vertices[v]->pos +
        dir * ((radioVertice * std::cos(semiangulo)) + altura);

    // Vistos desde el centro del bucle, los anclajes están a ±alfa de la
    // dirección base; el arco exterior pasa por ella.
    const float alfa = std::atan2(semicuerda, -altura);

    return {
        .centro    = centro,
        .radio     = radio,
        .anguloIni = ANGULO_BASE_BUCLE - alfa,
        .anguloFin = ANGULO_BASE_BUCLE + alfa,
        .exterior  = centro + dir * radio,
    };
}

void Grafo::dibujarArista(ImDrawList* drawList, size_t aristaIdx) {
    if (!aristas[aristaIdx]) {
        return;
    }

    const auto& tema = Editor::tema();

    const bool enRuta       = esAristaEnRuta(aristaIdx);
    const bool seleccionada = elementoSeleccionado &&
                              !elementoSeleccionado->esVertice &&
                              elementoSeleccionado->indice == aristaIdx;
    const bool enHover      = elementoHover && !elementoHover->esVertice &&
                              elementoHover->indice == aristaIdx;
    const ImColor color =
        coloresElemento(tema, enRuta, seleccionada, enHover).borde;

    const float grosorReal = Editor::virtualAReal(
        Editor::escalarConFuente(enRuta ? ANCHO_ARISTA * 1.35F : ANCHO_ARISTA));
    const float radioContacto = Editor::escalarConFuente(RADIO_VERTICE);
    const float largoFlecha =
        dirigido ? Editor::escalarConFuente(LARGO_FLECHA) : 0.0F;
    const float anchoFlecha = Editor::escalarConFuente(ANCHO_FLECHA);

    if (aristas[aristaIdx]->inicio == aristas[aristaIdx]->fin) {
        const Bucle bucle = calcularBucle(aristaIdx);
        const float anguloCorte =
            bucle.anguloFin - (largoFlecha * 0.7F / bucle.radio);

        drawList->PathArcTo(Editor::virtualAReal(bucle.centro),
                            Editor::virtualAReal(bucle.radio), bucle.anguloIni,
                            anguloCorte);
        drawList->PathStroke(color, 0, grosorReal);

        if (dirigido) {
            const ImVec2 punta =
                bucle.centro +
                ImVec2(std::cos(bucle.anguloFin), std::sin(bucle.anguloFin)) *
                    bucle.radio;
            const ImVec2 tangente = {-std::sin(bucle.anguloFin),
                                     std::cos(bucle.anguloFin)};
            dibujarFlecha(drawList, punta, tangente, color, largoFlecha,
                          anchoFlecha);
        }
        return;
    }

    const CurvaArista curva = calcularCurvaArista(aristaIdx);
    const ImVec2 delta      = curva.p2 - curva.p0;
    const float distTotal   = std::hypot(delta.x, delta.y);
    if (distTotal < EPS_DIST) {
        return;
    }

    if (distTotal <= radioContacto) {
        drawList->AddLine(Editor::virtualAReal(curva.p0),
                          Editor::virtualAReal(curva.p2), color, grosorReal);
        return;
    }

    const float tPunta =
        parametroADistanciaDeFin(curva.p0, curva.p1, curva.p2, radioContacto);
    const float tCorte = parametroADistanciaDeFin(
        curva.p0, curva.p1, curva.p2, radioContacto + (largoFlecha * 0.7F));

    if (tCorte > 0.0F) {
        const ImVec2 finLinea =
            puntoBezier(curva.p0, curva.p1, curva.p2, tCorte);
        if (curva.esCurva) {
            const ImVec2 controlRecortado =
                curva.p0 + (curva.p1 - curva.p0) * tCorte;
            drawList->AddBezierQuadratic(Editor::virtualAReal(curva.p0),
                                         Editor::virtualAReal(controlRecortado),
                                         Editor::virtualAReal(finLinea), color,
                                         grosorReal);
        } else {
            drawList->AddLine(Editor::virtualAReal(curva.p0),
                              Editor::virtualAReal(finLinea), color,
                              grosorReal);
        }
    }

    const ImVec2 punta = puntoBezier(curva.p0, curva.p1, curva.p2, tPunta);
    const ImVec2 tangente =
        tangenteBezier(curva.p0, curva.p1, curva.p2, tPunta);
    const float normaTangente = std::hypot(tangente.x, tangente.y);

    if (dirigido && normaTangente > EPS_TANGENTE) {
        dibujarFlecha(drawList, punta, tangente / normaTangente, color,
                      largoFlecha, anchoFlecha);
    }
}

Grafo::CajaPeso Grafo::calcularCajaPeso(size_t aristaIdx) const {
    CajaPeso caja{.centro      = {0, 0},
                  .mitadTamano = {0, 0},
                  .altoTexto   = 0.0F,
                  .anchoTexto  = 0.0F,
                  .texto       = "",
                  .visible     = false,};
    if (aristaIdx >= aristas.size() || !aristas[aristaIdx]) {
        return caja;
    }

    const Arista& arista = *aristas[aristaIdx];
    if (arista.inicio == arista.fin) {
        caja.centro = calcularBucle(aristaIdx).exterior;
    } else {
        const CurvaArista curva = calcularCurvaArista(aristaIdx);
        const ImVec2 delta      = curva.p2 - curva.p0;

        if (std::hypot(delta.x, delta.y) <=
            Editor::escalarConFuente(RADIO_VERTICE)) {
            return caja;
        }

        caja.centro = puntoBezier(curva.p0, curva.p1, curva.p2, MEDIO);
    }

    caja.texto     = formatearPeso(arista.peso);
    caja.altoTexto = Editor::escalarConFuente(TAMANO_PESO_ARISTA);

    const ImVec2 tamanoBase = ImGui::CalcTextSize(caja.texto.c_str());
    caja.anchoTexto = (tamanoBase.y > 0.0F)
                          ? (tamanoBase.x * (caja.altoTexto / tamanoBase.y))
                          : caja.altoTexto;

    const float padX = caja.altoTexto * 0.4F;
    const float padY = caja.altoTexto * 0.22F;
    caja.mitadTamano = {
        (std::max(caja.anchoTexto, caja.altoTexto * ESCALA_ALTO_TEXTO) *
         MEDIO) +
            padX,
        (caja.altoTexto * MEDIO) + padY};
    caja.visible = true;

    return caja;
}

void Grafo::dibujarPesoArista(ImDrawList* drawList, size_t aristaIdx) {
    const CajaPeso caja = calcularCajaPeso(aristaIdx);
    if (!caja.visible) {
        return;
    }

    const auto& tema  = Editor::tema();
    const bool enRuta = esAristaEnRuta(aristaIdx);
    const bool seleccionada =
        (elementoSeleccionado && !elementoSeleccionado->esVertice &&
         elementoSeleccionado->indice == aristaIdx) ||
        (aristaEditandoPeso && *aristaEditandoPeso == aristaIdx);
    const bool enHover = elementoHover && !elementoHover->esVertice &&
                         elementoHover->indice == aristaIdx;
    const auto [colorBorde, colorRelleno, colorTexto] =
        coloresElemento(tema, enRuta, seleccionada, enHover);

    const ImVec2 minReal = Editor::virtualAReal(caja.centro - caja.mitadTamano);
    const ImVec2 maxReal = Editor::virtualAReal(caja.centro + caja.mitadTamano);
    const float redondeoReal = Editor::virtualAReal(caja.altoTexto * 0.35F);
    const float bordeReal =
        Editor::virtualAReal(Editor::escalarConFuente(BORDE_PESO_ARISTA));

    drawList->AddRectFilled(minReal, maxReal, colorRelleno, redondeoReal);
    drawList->AddRect(minReal, maxReal, colorBorde, redondeoReal, 0, bordeReal);

    const float tamanoFuenteReal = Editor::virtualAReal(caja.altoTexto);
    const ImVec2 tamanoTextoReal(Editor::virtualAReal(caja.anchoTexto),
                                 tamanoFuenteReal);
    const ImVec2 posTextoReal =
        Editor::virtualAReal(caja.centro) - tamanoTextoReal * 0.5F;

    drawList->AddText(ImGui::GetFont(), tamanoFuenteReal, posTextoReal,
                      colorTexto, caja.texto.c_str());
}

void Grafo::confirmarPeso() {
    if (!std::isfinite(pesoEnEdicion) || pesoEnEdicion < 0.0F) {
        errorPeso = "El peso debe ser un número >= 0.";
        return;
    }
    if (pesoEnEdicion == 0.0F) {
        pesoEnEdicion = 0.0F;
    }
    aristas[*aristaEditandoPeso]->peso = pesoEnEdicion;
    actualizarRutaSiActiva();
    aristaEditandoPeso = {};
    errorPeso.clear();
    ImGui::CloseCurrentPopup();
}

void Grafo::dibujarPopupPeso() {
    if (solicitarPopupPeso) {
        if (aristaEditandoPeso && *aristaEditandoPeso < aristas.size() &&
            aristas[*aristaEditandoPeso]) {
            const CajaPeso caja = calcularCajaPeso(*aristaEditandoPeso);
            if (caja.visible) {
                ImGui::SetNextWindowPos(Editor::virtualAReal(caja.centro),
                                        ImGuiCond_Appearing,
                                        ImVec2(MEDIO, MEDIO));
            }
            ImGui::OpenPopup("EditarPesoArista");
        } else {
            aristaEditandoPeso = {};
        }
        solicitarPopupPeso = false;
    }

    if (ImGui::BeginPopup("EditarPesoArista")) {
        if (!aristaEditandoPeso || *aristaEditandoPeso >= aristas.size() ||
            !aristas[*aristaEditandoPeso]) {
            aristaEditandoPeso = {};
            errorPeso.clear();
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return;
        }

        const Arista& arista        = *aristas[*aristaEditandoPeso];
        const string& nombreOrigen  = vertices[arista.inicio]->nombre;
        const string& nombreDestino = vertices[arista.fin]->nombre;

        ImGui::Text("Peso (%s -> %s):", nombreOrigen.c_str(),
                    nombreDestino.c_str());

        if (enfocarInputPeso) {
            ImGui::SetKeyboardFocusHere();
            enfocarInputPeso = false;
        }

        ImGui::SetNextItemWidth(Editor::escalarConFuente(ANCHO_INPUT_PESO));
        const bool confirmarConEnter =
            ImGui::InputFloat("##PesoArista", &pesoEnEdicion, 0.0F, 0.0F, "%g",
                              ImGuiInputTextFlags_EnterReturnsTrue |
                                  ImGuiInputTextFlags_AutoSelectAll);

        if (!errorPeso.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, COLOR_ERROR);
            ImGui::TextUnformatted(errorPeso.c_str());
            ImGui::PopStyleColor();
        }

        if (ImGui::Button("Aceptar") || confirmarConEnter) {
            confirmarPeso();
        }

        ImGui::SameLine();

        if (ImGui::Button("Cancelar")) {
            aristaEditandoPeso = {};
            errorPeso.clear();
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    } else if (aristaEditandoPeso) {
        aristaEditandoPeso = {};
        errorPeso.clear();
    }
}

std::optional<size_t> Grafo::seleccionarPesoArista() const {
    for (size_t i = aristas.size(); i-- > 0;) {
        const CajaPeso caja = calcularCajaPeso(i);
        if (!caja.visible) {
            continue;
        }

        if (std::abs(mousePos.x - caja.centro.x) <= caja.mitadTamano.x &&
            std::abs(mousePos.y - caja.centro.y) <= caja.mitadTamano.y) {
            return i;
        }
    }
    return {};
}

bool Grafo::esVerticeEnRuta(size_t verticeIdx) const {
    return rutaResaltadaActiva && verticeIdx < verticesEnRuta.size() &&
           verticesEnRuta[verticeIdx];
}

bool Grafo::esAristaEnRuta(size_t aristaIdx) const {
    return rutaResaltadaActiva && aristaIdx < aristasEnRuta.size() &&
           aristasEnRuta[aristaIdx];
}

void Grafo::actualizarRutaSiActiva() {
    if (!rutaResaltadaActiva) {
        return;
    }

    if (hayInicioYFin()) {
        rutaMasRapida();
    } else {
        verticesEnRuta.clear();
        aristasEnRuta.clear();
        resultadoRuta            = ResultadoRuta{};
        resultadoRuta.calculada  = true;
        resultadoRuta.encontrada = false;
        resultadoRuta.nombreInicio =
            (inicio && *inicio < vertices.size() && vertices[*inicio])
                ? vertices[*inicio]->nombre
                : "";
        resultadoRuta.nombreFin =
            (fin && *fin < vertices.size() && vertices[*fin])
                ? vertices[*fin]->nombre
                : "";
        resultadoRuta.mensajeError =
            "Define un vértice de inicio y otro de fin para calcular la ruta.";
    }
}

std::optional<size_t> Grafo::seleccionarVertice() const {
    size_t i = 0;
    for (const auto& vertice : vertices) {
        if (!vertice) {
            i++;
            continue;
        }

        auto d = mousePos - vertice->pos;
        if (std::hypot(d.x, d.y) <= (RADIO_VERTICE + BORDE_VERTICE)) {
            return i;
        }
        i++;
    }
    return {};
}

std::optional<size_t> Grafo::seleccionarArista() const {
    if (auto aristaPorPeso = seleccionarPesoArista()) {
        return aristaPorPeso;
    }

    std::optional<size_t> mejorArista;
    float mejorDistancia = Editor::escalarConFuente(ANCHO_ARISTA);

    for (size_t i = 0; i < aristas.size(); i++) {
        if (!aristas[i]) {
            continue;
        }

        if (aristas[i]->inicio == aristas[i]->fin) {
            const Bucle bucle = calcularBucle(i);
            const ImVec2 d    = mousePos - bucle.centro;
            const float distancia =
                std::abs(std::hypot(d.x, d.y) - bucle.radio);

            if (distancia <= mejorDistancia) {
                mejorDistancia = distancia;
                mejorArista    = i;
            }
            continue;
        }

        const CurvaArista curva = calcularCurvaArista(i);
        const int pasos = curva.esCurva ? SEGMENTOS_DETECCION_ARISTA : 1;

        ImVec2 a = curva.p0;
        for (int s = 1; s <= pasos; s++) {
            const float t  = static_cast<float>(s) / static_cast<float>(pasos);
            const ImVec2 b = (s == pasos)
                                 ? curva.p2
                                 : puntoBezier(curva.p0, curva.p1, curva.p2, t);

            const ImVec2 ab   = b - a;
            const float lenSq = (ab.x * ab.x) + (ab.y * ab.y);
            if (lenSq > EPS_LONGITUD) {
                const ImVec2 ap  = mousePos - a;
                const float proj = std::clamp(
                    ((ab.x * ap.x) + (ab.y * ap.y)) / lenSq, 0.0F, 1.0F);
                const ImVec2 d        = mousePos - (a + ab * proj);
                const float distancia = std::hypot(d.x, d.y);

                if (distancia <= mejorDistancia) {
                    mejorDistancia = distancia;
                    mejorArista    = i;
                }
            }

            a = b;
        }
    }

    return mejorArista;
}

// ----------------------------------------------------------------------------------------------------
// Public
// ----------------------------------------------------------------------------------------------------

Grafo::Grafo()
    : mousePos{0, 0},

      resultadoRuta() {}

void Grafo::dibujar() {
    auto* drawList = ImGui::GetWindowDrawList();

    for (size_t i = 0; i < aristas.size(); i++) {
        if (!esAristaEnRuta(i)) {
            dibujarArista(drawList, i);
        }
    }
    for (size_t i = 0; i < aristas.size(); i++) {
        if (esAristaEnRuta(i)) {
            dibujarArista(drawList, i);
        }
    }

    for (size_t i = 0; i < aristas.size(); i++) {
        if (!esAristaEnRuta(i)) {
            dibujarPesoArista(drawList, i);
        }
    }
    for (size_t i = 0; i < aristas.size(); i++) {
        if (esAristaEnRuta(i)) {
            dibujarPesoArista(drawList, i);
        }
    }

    if (inicioAristaNueva && vertices[*inicioAristaNueva]) {
        ImVec2 inicio = Editor::virtualAReal(vertices[*inicioAristaNueva]->pos);
        ImVec2 fin    = Editor::virtualAReal(mousePos);

        drawList->AddLine(
            inicio, fin, Editor::tema().borde,
            Editor::virtualAReal(Editor::escalarConFuente(ANCHO_ARISTA)));
    }

    for (size_t i = 0; i < vertices.size(); i++) {
        dibujarVertice(drawList, i);
    }

    dibujarPopupPeso();
}

void Grafo::addVertex(ImVec2 pos) {
    Vertice verticeNuevo = Vertice(pos);

    size_t idx;
    if (!verticesVacios.empty()) {
        idx = verticesVacios.back();
        verticesVacios.pop_back();
    } else {
        idx = vertices.size();
        vertices.emplace_back();
    }
    verticeNuevo.nombre = nuevoNombre(idx);

    vertices[idx] = verticeNuevo;

    elementoSeleccionado = {.esVertice = true, .indice = idx};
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
    if (!elementoHover || !elementoHover->esVertice || !inicioAristaNueva) {
        inicioAristaNueva = {};
        return false;
    }
    addEdge(inicioAristaNueva.value(), elementoHover->indice);

    inicioAristaNueva = {};

    return true;
}

void Grafo::eliminar() {
    if (!elementoSeleccionado) {
        return;
    }

    if (elementoSeleccionado->esVertice) {
        eliminarVertice();
    } else {
        eliminarArista();
    }
}

bool Grafo::hover(ImVec2 posicion) {
    mousePos = posicion;

    if (auto hover = seleccionarVertice()) {
        elementoHover = Elemento{.esVertice = true, .indice = hover.value()};
    } else if ((hover = seleccionarArista())) {
        elementoHover = Elemento{.esVertice = false, .indice = hover.value()};
    } else {
        elementoHover = {};
    }
    return elementoHover.has_value();
}

bool Grafo::seleccionar(ImVec2 posicion) {
    mousePos = posicion;

    if (auto seleccionado = seleccionarVertice()) {
        elementoSeleccionado =
            Elemento{.esVertice = true, .indice = seleccionado.value()};
    } else if ((seleccionado = seleccionarArista())) {
        elementoSeleccionado =
            Elemento{.esVertice = false, .indice = seleccionado.value()};
    } else {
        elementoSeleccionado = {};
    }
    elementoHover = elementoSeleccionado;

    return elementoSeleccionado.has_value();
}

void Grafo::mover(ImVec2 delta) {
    if (elementoSeleccionado && elementoSeleccionado->esVertice) {
        vertices[elementoSeleccionado->indice]->pos += delta;
    }
}

bool Grafo::iniciarEdicionPeso(ImVec2 pos) {
    mousePos = pos;

    if (seleccionarVertice()) {
        return false;
    }

    if (auto aristaIdx = seleccionarPesoArista()) {
        elementoSeleccionado =
            Elemento{.esVertice = false, .indice = *aristaIdx};
        aristaEditandoPeso = *aristaIdx;
        pesoEnEdicion      = aristas[*aristaIdx]->peso;
        errorPeso.clear();
        solicitarPopupPeso = true;
        enfocarInputPeso   = true;
        return true;
    }

    return false;
}

namespace {
/// @brief Arista saliente en la lista de adyacencia.
struct VecinoRuta {
    /// @brief Vértice al que llega.
    size_t destino;

    /// @brief Índice de la arista.
    size_t aristaIdx;

    /// @brief Peso de la arista.
    float peso;
};

/// @brief Resultado de Dijkstra sobre el grafo.
struct SalidaRuta {
    /// @brief Distancia mínima a cada vértice.
    std::vector<double> dist;

    /// @brief Vértice anterior en el camino mínimo.
    std::vector<std::optional<size_t>> prevVertice;

    /// @brief Arista usada para llegar a cada vértice.
    std::vector<std::optional<size_t>> prevArista;
};

/// @brief Caminos mínimos desde origen, parando al alcanzar destino.
SalidaRuta dijkstraRuta(
    const std::vector<std::vector<VecinoRuta>>& ady, size_t origen,
    size_t destino) {  // NOLINT(bugprone-easily-swappable-parameters)
    const size_t total = ady.size();
    SalidaRuta sal{.dist = std::vector<double>(
                       total, std::numeric_limits<double>::infinity()),
                   .prevVertice = std::vector<std::optional<size_t>>(total),
                   .prevArista  = std::vector<std::optional<size_t>>(total),};

    using Estado = std::pair<double, size_t>;
    std::priority_queue<Estado, std::vector<Estado>, std::greater<>> cola;
    sal.dist[origen] = 0.0;
    cola.emplace(0.0, origen);

    while (!cola.empty()) {
        const auto [distU, nodo] = cola.top();
        cola.pop();
        if (distU > sal.dist[nodo]) {
            continue;
        }
        if (nodo == destino) {
            break;
        }
        for (const auto& vec : ady[nodo]) {
            const double nueva = distU + static_cast<double>(vec.peso);
            if (nueva < sal.dist[vec.destino]) {
                sal.dist[vec.destino]        = nueva;
                sal.prevVertice[vec.destino] = nodo;
                sal.prevArista[vec.destino]  = vec.aristaIdx;
                cola.emplace(nueva, vec.destino);
            }
        }
    }
    return sal;
}
}  // namespace

void Grafo::rutaMasRapida() {
    resultadoRuta           = ResultadoRuta{};
    resultadoRuta.calculada = true;
    verticesEnRuta.assign(vertices.size(), false);
    aristasEnRuta.assign(aristas.size(), false);
    rutaResaltadaActiva = true;

    if (!inicio || !fin || *inicio >= vertices.size() ||
        *fin >= vertices.size() || !vertices[*inicio] || !vertices[*fin]) {
        resultadoRuta.mensajeError =
            "Define un vértice de inicio y otro de fin para calcular la ruta.";
        return;
    }

    const size_t origen  = *inicio;
    const size_t destino = *fin;
    const size_t n       = vertices.size();

    resultadoRuta.nombreInicio = vertices[origen]->nombre;
    resultadoRuta.nombreFin    = vertices[destino]->nombre;

    std::vector<std::vector<VecinoRuta>> adyacencia(n);
    for (size_t e = 0; e < aristas.size(); e++) {
        if (!aristas[e]) {
            continue;
        }

        const Arista& a = *aristas[e];
        if (a.inicio >= n || a.fin >= n || !vertices[a.inicio] ||
            !vertices[a.fin]) {
            continue;
        }

        if (!std::isfinite(a.peso) || a.peso < 0.0F) {
            resultadoRuta.mensajeError =
                "Dijkstra requiere pesos no negativos (>= 0).";
            return;
        }

        adyacencia[a.inicio].push_back(
            {.destino = a.fin, .aristaIdx = e, .peso = a.peso});
        if (!dirigido && a.inicio != a.fin) {
            adyacencia[a.fin].push_back(
                {.destino = a.inicio, .aristaIdx = e, .peso = a.peso});
        }
    }

    const auto [dist, prevVertice, prevArista] =
        dijkstraRuta(adyacencia, origen, destino);

    if (!std::isfinite(dist[destino])) {
        resultadoRuta.encontrada = false;
        return;
    }

    std::vector<size_t> caminoVertices;
    std::vector<size_t> caminoAristas;

    size_t actual = destino;
    while (actual != origen) {
        caminoVertices.push_back(actual);
        if (!prevVertice[actual] || !prevArista[actual]) {
            resultadoRuta.encontrada = false;
            return;
        }
        caminoAristas.push_back(*prevArista[actual]);
        actual = *prevVertice[actual];
    }
    caminoVertices.push_back(origen);

    std::ranges::reverse(caminoVertices);
    std::ranges::reverse(caminoAristas);

    for (size_t vIdx : caminoVertices) {
        verticesEnRuta[vIdx] = true;
        resultadoRuta.nombresCamino.push_back(vertices[vIdx]->nombre);
    }

    for (size_t aIdx : caminoAristas) {
        aristasEnRuta[aIdx] = true;
        resultadoRuta.pesosCamino.push_back(aristas[aIdx]->peso);
    }

    resultadoRuta.pesoTotal  = (dist[destino] == 0.0) ? 0.0 : dist[destino];
    resultadoRuta.encontrada = true;
}

void Grafo::limpiarRutaOptima() {
    rutaResaltadaActiva = false;
    verticesEnRuta.clear();
    aristasEnRuta.clear();
    resultadoRuta = ResultadoRuta{};
}

const Grafo::ResultadoRuta& Grafo::obtenerResultadoRuta() const {
    return resultadoRuta;
}

bool Grafo::esDirigido() const { return dirigido; }

void Grafo::establecerDirigido(bool valor) {
    if (dirigido == valor) {
        return;
    }

    dirigido = valor;
    actualizarRutaSiActiva();
}

bool Grafo::hayVerticeSeleccionado() const {
    return elementoSeleccionado && elementoSeleccionado->esVertice &&
           elementoSeleccionado->indice < vertices.size() &&
           vertices[elementoSeleccionado->indice].has_value();
}

bool Grafo::hayInicioYFin() const {
    return inicio.has_value() && fin.has_value();
}

void Grafo::establecerInicio() {
    if (!hayVerticeSeleccionado()) {
        return;
    }

    size_t idx = elementoSeleccionado->indice;

    if (inicio && *inicio == idx) {
        inicio = {};
        actualizarRutaSiActiva();
        return;
    }

    inicio = idx;

    if (fin && *fin == idx) {
        fin = {};
    }
    actualizarRutaSiActiva();
}

void Grafo::establecerFin() {
    if (!hayVerticeSeleccionado()) {
        return;
    }

    size_t idx = elementoSeleccionado->indice;

    if (fin && *fin == idx) {
        fin = {};
        actualizarRutaSiActiva();
        return;
    }

    fin = idx;

    if (inicio && *inicio == idx) {
        inicio = {};
    }
    actualizarRutaSiActiva();
}

Grafo::MatrizAdyacencia Grafo::obtenerMatrizAdyacencia() const {
    MatrizAdyacencia tabla;

    std::vector<std::optional<size_t>> mapaVerticeAIndice(vertices.size());

    for (size_t i = 0; i < vertices.size(); i++) {
        if (!vertices[i]) {
            continue;
        }

        mapaVerticeAIndice[i] = tabla.nombres.size();
        tabla.nombres.push_back(vertices[i]->nombre);
    }

    const size_t n = tabla.nombres.size();
    tabla.matriz.assign(n, std::vector<std::optional<float>>(n, std::nullopt));

    for (const auto& e : aristas) {
        if (!e) {
            continue;
        }

        const Arista& arista = *e;
        if (arista.inicio >= vertices.size() || arista.fin >= vertices.size()) {
            continue;
        }
        if (!mapaVerticeAIndice[arista.inicio] ||
            !mapaVerticeAIndice[arista.fin]) {
            continue;
        }

        const size_t fila = *mapaVerticeAIndice[arista.inicio];
        const size_t col  = *mapaVerticeAIndice[arista.fin];

        const auto actualizarCelda = [&](size_t f, size_t c) {
            auto& celda = tabla.matriz[f][c];
            if (!celda || arista.peso < *celda) {
                celda = (arista.peso == 0.0F) ? 0.0F : arista.peso;
            }
        };
        actualizarCelda(fila, col);
        if (!dirigido) {
            actualizarCelda(col, fila);
        }
    }

    return tabla;
}

bool Grafo::guardarEnArchivo(const string& ruta, string& error) const {
    if (ruta.empty()) {
        error = "La ruta del archivo está vacía.";
        return false;
    }

    std::ofstream archivo(ruta);
    if (!archivo.is_open()) {
        error = "No se pudo abrir el archivo para escritura.";
        return false;
    }

    archivo.imbue(std::locale::classic());
    archivo << "GRAFINADOR 1\n";
    if (!dirigido) {
        archivo << "NO_DIRIGIDO\n";
    }

    std::vector<std::optional<size_t>> mapaVertice(vertices.size());
    size_t siguienteIdx = 0;

    for (size_t i = 0; i < vertices.size(); i++) {
        if (!vertices[i]) {
            continue;
        }

        mapaVertice[i] = siguienteIdx++;
        archivo << "V " << vertices[i]->pos.x << ' ' << vertices[i]->pos.y
                << ' ' << std::quoted(vertices[i]->nombre) << '\n';
    }

    for (const auto& e : aristas) {
        if (!e) {
            continue;
        }

        const Arista& arista = *e;
        if (arista.inicio >= vertices.size() || arista.fin >= vertices.size()) {
            continue;
        }
        if (!mapaVertice[arista.inicio] || !mapaVertice[arista.fin]) {
            continue;
        }

        archivo << "A " << *mapaVertice[arista.inicio] << ' '
                << *mapaVertice[arista.fin] << ' ' << arista.peso << '\n';
    }

    if (inicio && *inicio < vertices.size() && mapaVertice[*inicio]) {
        archivo << "INICIO " << *mapaVertice[*inicio] << '\n';
    }

    if (fin && *fin < vertices.size() && mapaVertice[*fin]) {
        archivo << "FIN " << *mapaVertice[*fin] << '\n';
    }

    if (!archivo.good()) {
        error = "Error al escribir los datos en el archivo.";
        return false;
    }

    error.clear();
    return true;
}

bool Grafo::cargarDesdeDataset(const string& ruta, string& error) {
    DatasetGrafo dataset;
    if (!dataset.cargarDesdeArchivo(ruta, error)) {
        return false;
    }

    const auto& nombres    = dataset.obtenerNombresVertices();
    const auto& aristasRaw = dataset.obtenerAristas();

    if (nombres.size() > MAX_VERTICES_DIBUJO ||
        aristasRaw.size() > MAX_ARISTAS_DIBUJO) {
        error = "El grafo es demasiado grande para dibujarlo (" +
                std::to_string(nombres.size()) + " vértices y " +
                std::to_string(aristasRaw.size()) + " aristas; máximo " +
                std::to_string(MAX_VERTICES_DIBUJO) + " y " +
                std::to_string(MAX_ARISTAS_DIBUJO) +
                "). Ábrelo con Fichero -> Abrir dataset.";
        return false;
    }

    std::vector<std::pair<size_t, size_t>> pares;
    pares.reserve(aristasRaw.size());
    for (const auto& a : aristasRaw) {
        if (a.origen < nombres.size() && a.destino < nombres.size()) {
            pares.emplace_back(a.origen, a.destino);
        }
    }

    const std::vector<ImVec2> posiciones =
        distribuirVertices(nombres.size(), pares);

    reiniciar();
    for (size_t i = 0; i < nombres.size(); i++) {
        Vertice v(posiciones[i]);
        v.nombre = nombres[i];
        vertices.emplace_back(v);
    }

    for (size_t i = 0; i < pares.size(); i++) {
        Arista a(pares[i].first, pares[i].second);
        a.peso = aristasRaw[i].peso;
        aristas.emplace_back(a);
        vertices[a.inicio]->salientes.push_back(a.fin);
        vertices[a.fin]->entrantes.push_back(a.inicio);
    }

    dirigido = true;
    error.clear();
    limpiarRutaOptima();
    return true;
}

namespace {
/// @brief Guarda en error el mensaje con el número de línea y devuelve false.
bool errorLineaGraf(string& error, const string& msg, size_t numLinea) {
    error = msg + " en la línea " + std::to_string(numLinea) + ".";
    return false;
}
}  // namespace

bool Grafo::procesarLineaGraf(const string& tipo, std::istringstream& flujo,
                              size_t numLinea, DatosCarga& datos,
                              string& error) {
    if (tipo == "V") {
        float posX = 0.0F;
        float posY = 0.0F;
        string nombre;
        if (!(flujo >> posX >> posY >> std::quoted(nombre))) {
            return errorLineaGraf(error, "Vértice mal formado", numLinea);
        }
        Vertice vertice({posX, posY});
        vertice.nombre = nombre;
        datos.vertices.push_back(vertice);
    } else if (tipo == "A") {
        size_t origen  = 0;
        size_t destino = 0;
        float peso     = 1.0F;
        if (!(flujo >> origen >> destino >> peso)) {
            return errorLineaGraf(error, "Arista mal formada", numLinea);
        }
        Arista arista(origen, destino);
        arista.peso = peso;
        datos.aristas.push_back(arista);
    } else if (tipo == "INICIO" || tipo == "FIN") {
        size_t idx = 0;
        if (!(flujo >> idx)) {
            return errorLineaGraf(error, "Índice de " + tipo + " inválido",
                                  numLinea);
        }
        (tipo == "INICIO" ? datos.inicio : datos.fin) = idx;
    } else if (tipo == "NO_DIRIGIDO") {
        datos.dirigido = false;
    } else {
        return errorLineaGraf(error, "Elemento desconocido '" + tipo + "'",
                              numLinea);
    }
    return true;
}

bool Grafo::validarDatosCarga(const DatosCarga& datos, string& error) {
    const size_t total = datos.vertices.size();
    for (const auto& arista : datos.aristas) {
        if (arista.inicio >= total || arista.fin >= total) {
            error =
                "El archivo contiene una arista con índices de vértice "
                "inválidos.";
            return false;
        }
    }
    if (datos.inicio && *datos.inicio >= total) {
        error = "El índice de INICIO está fuera de rango.";
        return false;
    }
    if (datos.fin && *datos.fin >= total) {
        error = "El índice de FIN está fuera de rango.";
        return false;
    }
    if (datos.inicio && datos.fin && *datos.inicio == *datos.fin) {
        error = "INICIO y FIN no pueden apuntar al mismo vértice.";
        return false;
    }
    return true;
}

bool Grafo::cargarDesdeArchivo(const string& ruta, string& error) {
    if (ruta.empty()) {
        error = "La ruta del archivo está vacía.";
        return false;
    }

    std::ifstream archivo(ruta);
    if (!archivo.is_open()) {
        error = "No se pudo abrir el archivo para lectura.";
        return false;
    }
    archivo.imbue(std::locale::classic());

    string linea;
    size_t numLinea    = 0;
    bool cabeceraLeida = false;
    DatosCarga datos;

    while (std::getline(archivo, linea)) {
        numLinea++;
        std::istringstream flujo(linea);
        flujo.imbue(std::locale::classic());

        string tipo;
        if (!(flujo >> tipo) || tipo[0] == '#') {
            continue;
        }
        if (!cabeceraLeida) {
            int version = 0;
            if (tipo != "GRAFINADOR" || !(flujo >> version) || version != 1) {
                return cargarDesdeDataset(ruta, error);
            }
            cabeceraLeida = true;
        } else if (!procesarLineaGraf(tipo, flujo, numLinea, datos, error)) {
            return false;
        }
    }

    if (!cabeceraLeida) {
        error = "El archivo está vacío o no tiene cabecera válida.";
        return false;
    }
    if (!validarDatosCarga(datos, error)) {
        return false;
    }

    reiniciar();
    vertices.reserve(datos.vertices.size());
    for (const auto& vertice : datos.vertices) {
        vertices.emplace_back(vertice);
    }
    aristas.reserve(datos.aristas.size());
    for (const auto& arista : datos.aristas) {
        aristas.emplace_back(arista);
        vertices[arista.inicio]->salientes.push_back(arista.fin);
        vertices[arista.fin]->entrantes.push_back(arista.inicio);
    }
    inicio   = datos.inicio;
    dirigido = datos.dirigido;
    fin      = datos.fin;

    error.clear();
    limpiarRutaOptima();
    return true;
}
