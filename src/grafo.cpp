
#define IMGUI_DEFINE_MATH_OPERATORS

#include <cmath>
#include <stdexcept>
#include <algorithm>
#include <numbers>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <locale>
#include <cstdio>
#include <queue>
#include <limits>
#include <functional>
#include <chrono>

#include "editor.hpp"
#include "grafo.hpp"

using std::string;
using inador::Grafo;
using inador::DatasetGrafo;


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

    /// @brief Color del indicador visual para el vértice de inicio.
    const ImColor COLOR_INICIO(22, 163, 74);

    /// @brief Color del indicador visual para el vértice de fin.
    const ImColor COLOR_FIN(220, 38, 38);

    /// @brief Tamaño de fuente (virtual) de la etiqueta de inicio/fin sobre el vértice.
    constexpr float TAMANO_ETIQUETA_ROL = 22.0f;

    /// @attention ESCALAR CON FUENTE
    /// @brief Separación lateral (virtual) del punto de control entre aristas que unen la misma pareja de vértices.
    constexpr float SEPARACION_ARISTAS = 90.0f;

    /// @attention ESCALAR CON FUENTE
    /// @brief Longitud de la punta de flecha de las aristas (virtual).
    constexpr float LARGO_FLECHA = 26.0f;

    /// @attention ESCALAR CON FUENTE
    /// @brief Ancho de la base de la punta de flecha de las aristas (virtual).
    constexpr float ANCHO_FLECHA = 22.0f;

    /// @brief Número de segmentos usados para aproximar una arista curva al comprobar hover o selección.
    constexpr int SEGMENTOS_DETECCION_ARISTA = 16;

    /// @attention ESCALAR CON FUENTE
    /// @brief Tamaño de fuente (virtual) de la etiqueta de peso sobre cada arista.
    constexpr float TAMANO_PESO_ARISTA = 24.0f;

    /// @attention ESCALAR CON FUENTE
    /// @brief Grosor del borde (virtual) de la etiqueta de peso.
    constexpr float BORDE_PESO_ARISTA = 3.0f;

    /// @brief Formatea un peso numérico de forma compacta (sin ceros decimales innecesarios).
    /// @param peso El valor numérico del peso.
    /// @return Cadena formateada del peso.
    string formatearPeso(float peso) {
        if (peso == 0.0f) { peso = 0.0f; }
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%g", peso);
        return string(buf);
    }

    /// @brief Evalúa un punto de una curva de Bézier cuadrática en el parámetro t en [0, 1].
    /// @param p0 Punto inicial.
    /// @param p1 Punto de control.
    /// @param p2 Punto final.
    /// @param t Parámetro entre 0 y 1.
    /// @return El punto B(t) sobre la curva.
    ImVec2 puntoBezier(ImVec2 p0, ImVec2 p1, ImVec2 p2, float t) {
        const float u = 1.0f - t;
        return p0 * (u * u) + p1 * (2.0f * u * t) + p2 * (t * t);
    }

    /// @brief Calcula el vector tangente (sin normalizar) de una curva de Bézier cuadrática en t.
    /// @param p0 Punto inicial.
    /// @param p1 Punto de control.
    /// @param p2 Punto final.
    /// @param t Parámetro entre 0 y 1.
    /// @return El vector derivada B'(t).
    ImVec2 tangenteBezier(ImVec2 p0, ImVec2 p1, ImVec2 p2, float t) {
        return (p1 - p0) * (2.0f * (1.0f - t)) + (p2 - p1) * (2.0f * t);
    }

    /// @brief Busca el parámetro t en [0, 1] donde la curva se encuentra a la distancia indicada de p2.
    /// @param p0 Punto inicial.
    /// @param p1 Punto de control.
    /// @param p2 Punto final.
    /// @param distanciaObjetivo Distancia deseada respecto a p2.
    /// @return El parámetro t aproximado mediante búsqueda binaria.
    float parametroADistanciaDeFin(ImVec2 p0, ImVec2 p1, ImVec2 p2, float distanciaObjetivo) {
        float lo = 0.0f;
        float hi = 1.0f;

        for (int iter = 0; iter < 12; iter++) {
            const float mid = (lo + hi) * 0.5f;
            const ImVec2 d = puntoBezier(p0, p1, p2, mid) - p2;

            if (std::hypot(d.x, d.y) > distanciaObjetivo) {
                lo = mid;
            } else {
                hi = mid;
            }
        }

        return hi;
    }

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
    actualizarRutaSiActiva();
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
    if (aristaEditandoPeso && *aristaEditandoPeso == arista) {
        aristaEditandoPeso = {};
        solicitarPopupPeso = false;
    }
}

void Grafo::eliminarVertice() {
    if (!elementoSeleccionado || !elementoSeleccionado->esVertice) { return; }

    size_t vertice = elementoSeleccionado->indice;

    vertices[vertice] = {};
    verticesVacios.push_back(vertice);

    if (inicio && *inicio == vertice) { inicio = {}; }
    if (fin && *fin == vertice) { fin = {}; }
    elementoSeleccionado = {};

    size_t i = 0;
    for (auto &arista : aristas) {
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
    if (!elementoSeleccionado || elementoSeleccionado->esVertice) { return; }

    removeEdgeUnchecked(elementoSeleccionado->indice);
    actualizarRutaSiActiva();
    
}

void Grafo::dibujarVertice(ImDrawList *drawList, size_t verticeIdx) {
    if (!vertices[verticeIdx]) { return; }

    const Vertice &vertice = *vertices[verticeIdx];

    const auto &tema = Editor::tema();

    ImColor colorBorde = tema.borde;
    ImColor colorRelleno = tema.fill;
    ImColor colorTexto = tema.texto;

    const bool enRuta = esVerticeEnRuta(verticeIdx);

    if (enRuta) {
        colorBorde = tema.ruta_borde;
        colorRelleno = tema.ruta_fill;
        colorTexto = tema.ruta_texto;

    } else if (elementoSeleccionado && elementoSeleccionado->esVertice && elementoSeleccionado->indice == verticeIdx) {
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
        Editor::virtualAReal(enRuta ? BORDE_VERTICE * 1.35f : BORDE_VERTICE)
    );

    const ImVec2 tamanoTexto = ImGui::CalcTextSize(vertice.nombre.c_str());

    const float escala = Editor::virtualAReal(Editor::escalarConFuente(TAMANO_TEXTO_VERTICE)) / std::max(tamanoTexto.x, tamanoTexto.y);

    const ImVec2 escalado = tamanoTexto * escala;

    const ImVec2 posicion = Editor::virtualAReal(vertice.pos);

    drawList->AddText(ImGui::GetFont(), escalado.y, posicion - escalado / 2.0f, colorTexto, vertice.nombre.c_str());

    const bool esInicio = inicio && *inicio == verticeIdx;
    const bool esFin = fin && *fin == verticeIdx;

    if (esInicio || esFin) {
        const ImColor colorRol = esInicio ? COLOR_INICIO : COLOR_FIN;
        const char *etiqueta = esInicio ? "INICIO" : "FIN";

        const float radioReal = Editor::virtualAReal(Editor::escalarConFuente(RADIO_VERTICE));
        const float bordeReal = Editor::virtualAReal(BORDE_VERTICE);

        drawList->AddCircle(
            posReal,
            radioReal + bordeReal * 1.1f,
            colorRol,
            0,
            bordeReal * 0.7f
        );

        const float tamanoFuenteEtiqueta = Editor::virtualAReal(Editor::escalarConFuente(TAMANO_ETIQUETA_ROL));
        const ImVec2 tamanoBase = ImGui::CalcTextSize(etiqueta);
        const ImVec2 tamanoEtiqueta = tamanoBase * (tamanoFuenteEtiqueta / tamanoBase.y);

        const float padX = tamanoFuenteEtiqueta * 0.35f;
        const float padY = tamanoFuenteEtiqueta * 0.15f;
        const ImVec2 posTexto = {
            posReal.x - tamanoEtiqueta.x / 2.0f,
            posReal.y - radioReal - bordeReal * 1.8f - tamanoEtiqueta.y - padY
        };

        drawList->AddRectFilled(
            posTexto - ImVec2(padX, padY),
            posTexto + tamanoEtiqueta + ImVec2(padX, padY),
            colorRol,
            padY * 2.0f
        );
        drawList->AddText(
            ImGui::GetFont(),
            tamanoFuenteEtiqueta,
            posTexto,
            ImColor(255, 255, 255),
            etiqueta
        );
    }
}

Grafo::CurvaArista Grafo::calcularCurvaArista(size_t aristaIdx) const {
    const Arista &arista = *aristas[aristaIdx];
    const ImVec2 p0 = vertices[arista.inicio]->pos;
    const ImVec2 p2 = vertices[arista.fin]->pos;
    const ImVec2 medio = (p0 + p2) * 0.5f;

    const size_t uMin = std::min(arista.inicio, arista.fin);
    const size_t uMax = std::max(arista.inicio, arista.fin);

    size_t orden = 0;
    size_t total = 0;

    for (size_t i = 0; i < aristas.size(); i++) {
        if (!aristas[i]) { continue; }

        const size_t aMin = std::min(aristas[i]->inicio, aristas[i]->fin);
        const size_t aMax = std::max(aristas[i]->inicio, aristas[i]->fin);

        if (aMin == uMin && aMax == uMax) {
            if (i < aristaIdx) { orden++; }
            total++;
        }
    }

    if (total <= 1) {
        return {p0, medio, p2, false};
    }

    const ImVec2 canon = vertices[uMax]->pos - vertices[uMin]->pos;
    const float longitud = std::hypot(canon.x, canon.y);
    if (longitud < 1e-3f) {
        return {p0, medio, p2, false};
    }

    const ImVec2 normal = {-canon.y / longitud, canon.x / longitud};
    const float desplazamiento = (static_cast<float>(orden) - static_cast<float>(total - 1) * 0.5f) * Editor::escalarConFuente(SEPARACION_ARISTAS);
    const bool esCurva = std::abs(desplazamiento) > 1e-3f;

    return {p0, medio + normal * desplazamiento, p2, esCurva};
}

// TODO: Gestionar el caso cuando hay multiples aristas entre la misma pareja de nodos.
void Grafo::dibujarArista(ImDrawList *drawList, size_t aristaIdx) {
    if (!aristas[aristaIdx]) { return; }

    const CurvaArista curva = calcularCurvaArista(aristaIdx);
    const ImVec2 delta = curva.p2 - curva.p0;
    const float distTotal = std::hypot(delta.x, delta.y);
    if (distTotal < 1e-3f) { return; }

    const auto &tema = Editor::tema();

    const bool enRuta = esAristaEnRuta(aristaIdx);

    ImColor color = tema.borde;
    if (enRuta) {
        color = tema.ruta_borde;
    } else if (elementoSeleccionado && !elementoSeleccionado->esVertice && elementoSeleccionado->indice == aristaIdx) {
        color = tema.borde_selected;
    } else if (elementoHover && !elementoHover->esVertice && elementoHover->indice == aristaIdx) {
        color = tema.borde_hover;
    }

    const float grosorReal = Editor::virtualAReal(Editor::escalarConFuente(enRuta ? ANCHO_ARISTA * 1.35f : ANCHO_ARISTA));
    const float radioContacto = Editor::escalarConFuente(RADIO_VERTICE);
    const float largoFlecha = Editor::escalarConFuente(LARGO_FLECHA);
    const float anchoFlecha = Editor::escalarConFuente(ANCHO_FLECHA);

    if (distTotal <= radioContacto) {
        drawList->AddLine(
            Editor::virtualAReal(curva.p0),
            Editor::virtualAReal(curva.p2),
            color,
            grosorReal
        );
        return;
    }

    const float tPunta = parametroADistanciaDeFin(curva.p0, curva.p1, curva.p2, radioContacto);
    const float tCorte = parametroADistanciaDeFin(curva.p0, curva.p1, curva.p2, radioContacto + largoFlecha * 0.7f);

    if (tCorte > 0.0f) {
        const ImVec2 finLinea = puntoBezier(curva.p0, curva.p1, curva.p2, tCorte);
        if (curva.esCurva) {
            const ImVec2 controlRecortado = curva.p0 + (curva.p1 - curva.p0) * tCorte;
            drawList->AddBezierQuadratic(
                Editor::virtualAReal(curva.p0),
                Editor::virtualAReal(controlRecortado),
                Editor::virtualAReal(finLinea),
                color,
                grosorReal
            );
        } else {
            drawList->AddLine(
                Editor::virtualAReal(curva.p0),
                Editor::virtualAReal(finLinea),
                color,
                grosorReal
            );
        }
    }

    const ImVec2 punta = puntoBezier(curva.p0, curva.p1, curva.p2, tPunta);
    const ImVec2 tangente = tangenteBezier(curva.p0, curva.p1, curva.p2, tPunta);
    const float normaTangente = std::hypot(tangente.x, tangente.y);

    if (normaTangente > 1e-4f) {
        const ImVec2 dir = tangente / normaTangente;
        const ImVec2 perp = {-dir.y, dir.x};

        const ImVec2 base = punta - dir * largoFlecha;
        const ImVec2 izq = base + perp * (anchoFlecha * 0.5f);
        const ImVec2 der = base - perp * (anchoFlecha * 0.5f);

        drawList->AddTriangleFilled(
            Editor::virtualAReal(punta),
            Editor::virtualAReal(izq),
            Editor::virtualAReal(der),
            color
        );
    }
}

Grafo::CajaPeso Grafo::calcularCajaPeso(size_t aristaIdx) const {
    CajaPeso caja{{0, 0}, {0, 0}, 0.0f, 0.0f, "", false};
    if (aristaIdx >= aristas.size() || !aristas[aristaIdx]) { return caja; }

    const CurvaArista curva = calcularCurvaArista(aristaIdx);
    const ImVec2 delta = curva.p2 - curva.p0;
    const float distTotal = std::hypot(delta.x, delta.y);
    const float radioContacto = Editor::escalarConFuente(RADIO_VERTICE);

    if (distTotal <= radioContacto) { return caja; }

    caja.centro = puntoBezier(curva.p0, curva.p1, curva.p2, 0.5f);
    caja.texto = formatearPeso(aristas[aristaIdx]->peso);
    caja.altoTexto = Editor::escalarConFuente(TAMANO_PESO_ARISTA);

    const ImVec2 tamanoBase = ImGui::CalcTextSize(caja.texto.c_str());
    caja.anchoTexto = (tamanoBase.y > 0.0f)
        ? (tamanoBase.x * (caja.altoTexto / tamanoBase.y))
        : caja.altoTexto;

    const float padX = caja.altoTexto * 0.4f;
    const float padY = caja.altoTexto * 0.22f;
    caja.mitadTamano = {
        std::max(caja.anchoTexto, caja.altoTexto * 0.65f) * 0.5f + padX,
        caja.altoTexto * 0.5f + padY
    };
    caja.visible = true;

    return caja;
}

void Grafo::dibujarPesoArista(ImDrawList *drawList, size_t aristaIdx) {
    const CajaPeso caja = calcularCajaPeso(aristaIdx);
    if (!caja.visible) { return; }

    const auto &tema = Editor::tema();
    ImColor colorBorde = tema.borde;
    ImColor colorRelleno = tema.fill;
    ImColor colorTexto = tema.texto;

    const bool enRuta = esAristaEnRuta(aristaIdx);
    const bool seleccionada = (elementoSeleccionado && !elementoSeleccionado->esVertice && elementoSeleccionado->indice == aristaIdx)
        || (aristaEditandoPeso && *aristaEditandoPeso == aristaIdx);
    const bool enHover = elementoHover && !elementoHover->esVertice && elementoHover->indice == aristaIdx;

    if (enRuta) {
        colorBorde = tema.ruta_borde;
        colorRelleno = tema.ruta_fill;
        colorTexto = tema.ruta_texto;
    } else if (seleccionada) {
        colorBorde = tema.borde_selected;
        colorRelleno = tema.fill_selected;
        colorTexto = tema.texto_selected;
    } else if (enHover) {
        colorBorde = tema.borde_hover;
        colorRelleno = tema.fill_hover;
        colorTexto = tema.texto_hover;
    }

    const ImVec2 minReal = Editor::virtualAReal(caja.centro - caja.mitadTamano);
    const ImVec2 maxReal = Editor::virtualAReal(caja.centro + caja.mitadTamano);
    const float redondeoReal = Editor::virtualAReal(caja.altoTexto * 0.35f);
    const float bordeReal = Editor::virtualAReal(Editor::escalarConFuente(BORDE_PESO_ARISTA));

    drawList->AddRectFilled(minReal, maxReal, colorRelleno, redondeoReal);
    drawList->AddRect(minReal, maxReal, colorBorde, redondeoReal, 0, bordeReal);

    const float tamanoFuenteReal = Editor::virtualAReal(caja.altoTexto);
    const ImVec2 tamanoTextoReal(Editor::virtualAReal(caja.anchoTexto), tamanoFuenteReal);
    const ImVec2 posTextoReal = Editor::virtualAReal(caja.centro) - tamanoTextoReal * 0.5f;

    drawList->AddText(
        ImGui::GetFont(),
        tamanoFuenteReal,
        posTextoReal,
        colorTexto,
        caja.texto.c_str()
    );
}

void Grafo::dibujarPopupPeso() {
    if (solicitarPopupPeso) {
        if (aristaEditandoPeso
            && *aristaEditandoPeso < aristas.size()
            && aristas[*aristaEditandoPeso]) {
            const CajaPeso caja = calcularCajaPeso(*aristaEditandoPeso);
            if (caja.visible) {
                ImGui::SetNextWindowPos(
                    Editor::virtualAReal(caja.centro),
                    ImGuiCond_Appearing,
                    ImVec2(0.5f, 0.5f)
                );
            }
            ImGui::OpenPopup("EditarPesoArista");
        } else {
            aristaEditandoPeso = {};
        }
        solicitarPopupPeso = false;
    }

    if (ImGui::BeginPopup("EditarPesoArista")) {
        if (!aristaEditandoPeso
            || *aristaEditandoPeso >= aristas.size()
            || !aristas[*aristaEditandoPeso]) {
            aristaEditandoPeso = {};
            errorPeso.clear();
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return;
        }

        const Arista &arista = *aristas[*aristaEditandoPeso];
        const string &nombreOrigen = vertices[arista.inicio]->nombre;
        const string &nombreDestino = vertices[arista.fin]->nombre;

        ImGui::Text("Peso (%s -> %s):", nombreOrigen.c_str(), nombreDestino.c_str());

        if (enfocarInputPeso) {
            ImGui::SetKeyboardFocusHere();
            enfocarInputPeso = false;
        }

        ImGui::SetNextItemWidth(Editor::escalarConFuente(150.0f));
        const bool confirmarConEnter = ImGui::InputFloat(
            "##PesoArista",
            &pesoEnEdicion,
            0.0f,
            0.0f,
            "%g",
            ImGuiInputTextFlags_EnterReturnsTrue | ImGuiInputTextFlags_AutoSelectAll
        );

        if (!errorPeso.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.35f, 0.35f, 1.0f));
            ImGui::TextUnformatted(errorPeso.c_str());
            ImGui::PopStyleColor();
        }

        if (ImGui::Button("Aceptar") || confirmarConEnter) {
            if (!std::isfinite(pesoEnEdicion) || pesoEnEdicion < 0.0f) {
                errorPeso = "El peso debe ser un número >= 0.";
            } else {
                if (pesoEnEdicion == 0.0f) { pesoEnEdicion = 0.0f; }
                aristas[*aristaEditandoPeso]->peso = pesoEnEdicion;
                actualizarRutaSiActiva();
                aristaEditandoPeso = {};
                errorPeso.clear();
                ImGui::CloseCurrentPopup();
            }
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
    for (size_t i = aristas.size(); i-- > 0; ) {
        const CajaPeso caja = calcularCajaPeso(i);
        if (!caja.visible) { continue; }

        if (std::abs(mousePos.x - caja.centro.x) <= caja.mitadTamano.x
            && std::abs(mousePos.y - caja.centro.y) <= caja.mitadTamano.y) {
            return i;
        }
    }
    return {};
}

bool Grafo::esVerticeEnRuta(size_t verticeIdx) const {
    return rutaResaltadaActiva
        && verticeIdx < verticesEnRuta.size()
        && verticesEnRuta[verticeIdx];
}

bool Grafo::esAristaEnRuta(size_t aristaIdx) const {
    return rutaResaltadaActiva
        && aristaIdx < aristasEnRuta.size()
        && aristasEnRuta[aristaIdx];
}

void Grafo::actualizarRutaSiActiva() {
    if (!rutaResaltadaActiva) { return; }

    if (hayInicioYFin()) {
        rutaMasRapida();
    } else {
        verticesEnRuta.clear();
        aristasEnRuta.clear();
        resultadoRuta = ResultadoRuta{};
        resultadoRuta.calculada = true;
        resultadoRuta.encontrada = false;
        resultadoRuta.nombreInicio = (inicio && *inicio < vertices.size() && vertices[*inicio])
            ? vertices[*inicio]->nombre : "";
        resultadoRuta.nombreFin = (fin && *fin < vertices.size() && vertices[*fin])
            ? vertices[*fin]->nombre : "";
        resultadoRuta.mensajeError = "Define un vértice de inicio y otro de fin para calcular la ruta.";
    }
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
    
    if (auto aristaPorPeso = seleccionarPesoArista()) {
        return aristaPorPeso;
    }
    
    std::optional<size_t> mejorArista;
    float mejorDistancia = Editor::escalarConFuente(ANCHO_ARISTA);

    for (size_t i = 0; i < aristas.size(); i++) {
        if (!aristas[i]) { continue; }

        const CurvaArista curva = calcularCurvaArista(i);
        const int pasos = curva.esCurva ? SEGMENTOS_DETECCION_ARISTA : 1;

        ImVec2 a = curva.p0;
        for (int s = 1; s <= pasos; s++) {
            const float t = static_cast<float>(s) / static_cast<float>(pasos);
            const ImVec2 b = (s == pasos) ? curva.p2 : puntoBezier(curva.p0, curva.p1, curva.p2, t);

            const ImVec2 ab = b - a;
            const float lenSq = ab.x * ab.x + ab.y * ab.y;
            if (lenSq > 1e-6f) {
                const ImVec2 ap = mousePos - a;
                const float proj = std::clamp((ab.x * ap.x + ab.y * ap.y) / lenSq, 0.0f, 1.0f);
                const ImVec2 d = mousePos - (a + ab * proj);
                const float distancia = std::hypot(d.x, d.y);

                if (distancia <= mejorDistancia) {
                    mejorDistancia = distancia;
                    mejorArista = i;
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
    : vertices(),
      aristas(),
      verticesVacios(),
      aristasVacias(),
      inicio{},
      fin{},
      inicioAristaNueva{},
      elementoSeleccionado{},
      elementoHover{},
      mousePos{0,0},
      aristaEditandoPeso{},
      pesoEnEdicion(1.0f),
      solicitarPopupPeso(false),
      enfocarInputPeso(false),
      errorPeso(),
      rutaResaltadaActiva(false),
      verticesEnRuta(),
      aristasEnRuta(),
      resultadoRuta()
{}

void Grafo::dibujar() {
    auto *drawList = ImGui::GetWindowDrawList();

    for (size_t i = 0; i < aristas.size(); i++) {
        if (!esAristaEnRuta(i)) { dibujarArista(drawList, i); }
    }
    for (size_t i = 0; i < aristas.size(); i++) {
        if (esAristaEnRuta(i)) { dibujarArista(drawList, i); }
    }

    for (size_t i = 0; i < aristas.size(); i++) {
        if (!esAristaEnRuta(i)) { dibujarPesoArista(drawList, i); }
    }
    for (size_t i = 0; i < aristas.size(); i++) {
        if (esAristaEnRuta(i)) { dibujarPesoArista(drawList, i); }
    }

    if (inicioAristaNueva && vertices[*inicioAristaNueva]){
        ImVec2 inicio = Editor::virtualAReal(vertices[*inicioAristaNueva]->pos);
        ImVec2 fin = Editor::virtualAReal(mousePos);

        drawList->AddLine(inicio, fin, Editor::tema().borde, Editor::virtualAReal(Editor::escalarConFuente(ANCHO_ARISTA)));
    }

    for (size_t i = 0; i < vertices.size(); i++) {
        dibujarVertice(drawList, i);
    }

    dibujarPopupPeso();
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

bool Grafo::iniciarEdicionPeso(ImVec2 pos) {
    mousePos = pos;

    if (seleccionarVertice()) { return false; }

    if (auto aristaIdx = seleccionarPesoArista()) {
        elementoSeleccionado = Elemento{false, *aristaIdx};
        aristaEditandoPeso = *aristaIdx;
        pesoEnEdicion = aristas[*aristaIdx]->peso;
        errorPeso.clear();
        solicitarPopupPeso = true;
        enfocarInputPeso = true;
        return true;
    }

    return false;
}

void Grafo::rutaMasRapida() {
    resultadoRuta = ResultadoRuta{};
    resultadoRuta.calculada = true;
    verticesEnRuta.assign(vertices.size(), false);
    aristasEnRuta.assign(aristas.size(), false);
    rutaResaltadaActiva = true;

    if (!inicio || !fin
        || *inicio >= vertices.size() || *fin >= vertices.size()
        || !vertices[*inicio] || !vertices[*fin]) {
        resultadoRuta.mensajeError = "Define un vértice de inicio y otro de fin para calcular la ruta.";
        return;
    }

    const size_t origen = *inicio;
    const size_t destino = *fin;
    const size_t n = vertices.size();

    resultadoRuta.nombreInicio = vertices[origen]->nombre;
    resultadoRuta.nombreFin = vertices[destino]->nombre;

    struct Vecino {
        size_t destino;
        size_t aristaIdx;
        float peso;
    };

    std::vector<std::vector<Vecino>> adyacencia(n);
    for (size_t e = 0; e < aristas.size(); e++) {
        if (!aristas[e]) { continue; }

        const Arista &a = *aristas[e];
        if (a.inicio >= n || a.fin >= n || !vertices[a.inicio] || !vertices[a.fin]) { continue; }

        if (!std::isfinite(a.peso) || a.peso < 0.0f) {
            resultadoRuta.mensajeError = "Dijkstra requiere pesos no negativos (>= 0).";
            return;
        }

        adyacencia[a.inicio].push_back({a.fin, e, a.peso});
    }

    const double INF = std::numeric_limits<double>::infinity();
    std::vector<double> dist(n, INF);
    std::vector<std::optional<size_t>> prevVertice(n);
    std::vector<std::optional<size_t>> prevArista(n);

    using Estado = std::pair<double, size_t>;
    std::priority_queue<Estado, std::vector<Estado>, std::greater<Estado>> cola;

    dist[origen] = 0.0;
    cola.push({0.0, origen});

    while (!cola.empty()) {
        const auto [d, u] = cola.top();
        cola.pop();

        if (d > dist[u]) { continue; }
        if (u == destino) { break; }

        for (const auto &vec : adyacencia[u]) {
            const double nuevaDist = d + static_cast<double>(vec.peso);
            if (nuevaDist < dist[vec.destino]) {
                dist[vec.destino] = nuevaDist;
                prevVertice[vec.destino] = u;
                prevArista[vec.destino] = vec.aristaIdx;
                cola.push({nuevaDist, vec.destino});
            }
        }
    }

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

    std::reverse(caminoVertices.begin(), caminoVertices.end());
    std::reverse(caminoAristas.begin(), caminoAristas.end());

    for (size_t vIdx : caminoVertices) {
        verticesEnRuta[vIdx] = true;
        resultadoRuta.nombresCamino.push_back(vertices[vIdx]->nombre);
    }

    for (size_t aIdx : caminoAristas) {
        aristasEnRuta[aIdx] = true;
        resultadoRuta.pesosCamino.push_back(aristas[aIdx]->peso);
    }

    resultadoRuta.pesoTotal = (dist[destino] == 0.0) ? 0.0 : dist[destino];
    resultadoRuta.encontrada = true;
}

void Grafo::limpiarRutaOptima() {
    rutaResaltadaActiva = false;
    verticesEnRuta.clear();
    aristasEnRuta.clear();
    resultadoRuta = ResultadoRuta{};
}

const Grafo::ResultadoRuta &Grafo::obtenerResultadoRuta() const {
    return resultadoRuta;
}

bool Grafo::hayVerticeSeleccionado() const {
    return elementoSeleccionado
        && elementoSeleccionado->esVertice
        && elementoSeleccionado->indice < vertices.size()
        && vertices[elementoSeleccionado->indice].has_value();
}

bool Grafo::hayInicioYFin() const {
    return inicio.has_value() && fin.has_value();
}

void Grafo::establecerInicio() {
    if (!hayVerticeSeleccionado()) { return; }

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
    if (!hayVerticeSeleccionado()) { return; }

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
        if (!vertices[i]) { continue; }

        mapaVerticeAIndice[i] = tabla.nombres.size();
        tabla.nombres.push_back(vertices[i]->nombre);
    }

    const size_t n = tabla.nombres.size();
    tabla.matriz.assign(n, std::vector<std::optional<float>>(n, std::nullopt));

    for (size_t e = 0; e < aristas.size(); e++) {
        if (!aristas[e]) { continue; }

        const Arista &arista = *aristas[e];
        if (arista.inicio >= vertices.size() || arista.fin >= vertices.size()) { continue; }
        if (!mapaVerticeAIndice[arista.inicio] || !mapaVerticeAIndice[arista.fin]) { continue; }

        const size_t fila = *mapaVerticeAIndice[arista.inicio];
        const size_t col = *mapaVerticeAIndice[arista.fin];

        auto &celda = tabla.matriz[fila][col];
        if (!celda || arista.peso < *celda) {
            celda = (arista.peso == 0.0f) ? 0.0f : arista.peso;
        }
    }

    return tabla;
}

bool Grafo::guardarEnArchivo(const string &ruta, string &error) const {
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

    std::vector<std::optional<size_t>> mapaVertice(vertices.size());
    size_t siguienteIdx = 0;

    for (size_t i = 0; i < vertices.size(); i++) {
        if (!vertices[i]) { continue; }

        mapaVertice[i] = siguienteIdx++;
        archivo << "V "
                << vertices[i]->pos.x << ' '
                << vertices[i]->pos.y << ' '
                << std::quoted(vertices[i]->nombre) << '\n';
    }

    for (size_t e = 0; e < aristas.size(); e++) {
        if (!aristas[e]) { continue; }

        const Arista &arista = *aristas[e];
        if (arista.inicio >= vertices.size() || arista.fin >= vertices.size()) { continue; }
        if (!mapaVertice[arista.inicio] || !mapaVertice[arista.fin]) { continue; }

        archivo << "A "
                << *mapaVertice[arista.inicio] << ' '
                << *mapaVertice[arista.fin] << ' '
                << arista.peso << '\n';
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

bool Grafo::cargarDesdeArchivo(const string &ruta, string &error) {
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
    size_t numLinea = 0;
    bool cabeceraLeida = false;

    std::vector<Vertice> nuevosVertices;
    std::vector<Arista> nuevasAristas;
    std::optional<size_t> nuevoInicio;
    std::optional<size_t> nuevoFin;

    while (std::getline(archivo, linea)) {
        numLinea++;

        std::istringstream ss(linea);
        ss.imbue(std::locale::classic());

        string tipo;
        if (!(ss >> tipo) || tipo[0] == '#') { continue; }

        if (!cabeceraLeida) {
            int version = 0;
            if (tipo != "GRAFINADOR" || !(ss >> version) || version != 1) {
                error = "Formato de archivo no reconocido (se esperaba 'GRAFINADOR 1').";
                return false;
            }
            cabeceraLeida = true;
            continue;
        }

        if (tipo == "V") {
            float x = 0.0f;
            float y = 0.0f;
            string nombre;

            if (!(ss >> x >> y >> std::quoted(nombre))) {
                error = "Vértice mal formado en la línea " + std::to_string(numLinea) + ".";
                return false;
            }

            Vertice v({x, y});
            v.nombre = nombre;
            nuevosVertices.push_back(v);

        } else if (tipo == "A") {
            size_t origen = 0;
            size_t destino = 0;
            float peso = 1.0f;

            if (!(ss >> origen >> destino >> peso)) {
                error = "Arista mal formada en la línea " + std::to_string(numLinea) + ".";
                return false;
            }

            Arista a(origen, destino);
            a.peso = peso;
            nuevasAristas.push_back(a);

        } else if (tipo == "INICIO") {
            size_t idx = 0;
            if (!(ss >> idx)) {
                error = "Índice de INICIO inválido en la línea " + std::to_string(numLinea) + ".";
                return false;
            }
            nuevoInicio = idx;

        } else if (tipo == "FIN") {
            size_t idx = 0;
            if (!(ss >> idx)) {
                error = "Índice de FIN inválido en la línea " + std::to_string(numLinea) + ".";
                return false;
            }
            nuevoFin = idx;

        } else {
            error = "Elemento desconocido '" + tipo + "' en la línea " + std::to_string(numLinea) + ".";
            return false;
        }
    }

    if (!cabeceraLeida) {
        error = "El archivo está vacío o no tiene cabecera válida.";
        return false;
    }

    for (const auto &a : nuevasAristas) {
        if (a.inicio >= nuevosVertices.size() || a.fin >= nuevosVertices.size() || a.inicio == a.fin) {
            error = "El archivo contiene una arista con índices de vértice inválidos.";
            return false;
        }
    }

    if (nuevoInicio && *nuevoInicio >= nuevosVertices.size()) {
        error = "El índice de INICIO está fuera de rango.";
        return false;
    }

    if (nuevoFin && *nuevoFin >= nuevosVertices.size()) {
        error = "El índice de FIN está fuera de rango.";
        return false;
    }

    if (nuevoInicio && nuevoFin && *nuevoInicio == *nuevoFin) {
        error = "INICIO y FIN no pueden apuntar al mismo vértice.";
        return false;
    }

    vertices.clear();
    aristas.clear();
    verticesVacios.clear();
    aristasVacias.clear();
    inicio = {};
    fin = {};
    inicioAristaNueva = {};
    elementoSeleccionado = {};
    elementoHover = {};
    aristaEditandoPeso = {};
    solicitarPopupPeso = false;
    enfocarInputPeso = false;
    errorPeso.clear();

    vertices.reserve(nuevosVertices.size());
    for (const auto &v : nuevosVertices) {
        vertices.push_back(v);
    }

    aristas.reserve(nuevasAristas.size());
    for (const auto &a : nuevasAristas) {
        aristas.push_back(a);
        vertices[a.inicio]->salientes.push_back(a.fin);
        vertices[a.fin]->entrantes.push_back(a.inicio);
    }

    inicio = nuevoInicio;
    fin = nuevoFin;

    error.clear();
    limpiarRutaOptima();
    return true;
}

// ----------------------------------------------------------------------------------------------------
// DatasetGrafo
// ----------------------------------------------------------------------------------------------------

namespace {
    string recortarTexto(const string &texto) {
        const size_t inicio = texto.find_first_not_of(" \t\r\n");
        if (inicio == string::npos) { return ""; }
        const size_t fin = texto.find_last_not_of(" \t\r\n");
        return texto.substr(inicio, fin - inicio + 1);
    }

    bool parsearFloatExacto(const string &token, float &valor) {
        std::istringstream ss(token);
        ss.imbue(std::locale::classic());
        return (ss >> valor) && ss.eof() && std::isfinite(valor);
    }

    bool parsearEnteroNoNegativo(const string &token, size_t &valor) {
        if (token.empty()) { return false; }
        for (char c : token) {
            if (c < '0' || c > '9') { return false; }
        }
        std::istringstream ss(token);
        ss.imbue(std::locale::classic());
        return (ss >> valor) && ss.eof();
    }

    bool esLineaComentarioGenerico(const string &lineaLimpia) {
        return lineaLimpia.empty()
            || lineaLimpia[0] == '#'
            || lineaLimpia[0] == '%'
            || (lineaLimpia.size() >= 2 && lineaLimpia[0] == '/' && lineaLimpia[1] == '/');
    }

    std::vector<string> tokenizarLineaDataset(string linea) {
        for (char &c : linea) {
            if (c == ',' || c == ';') { c = ' '; }
        }
        std::istringstream ss(linea);
        ss.imbue(std::locale::classic());

        std::vector<string> tokens;
        string tok;
        while (ss >> tok) {
            tokens.push_back(tok);
        }
        return tokens;
    }
}

DatasetGrafo::DatasetGrafo()
    : cargado(false),
      rutaArchivo(),
      formatoDetectado(),
      tiempoCargaMs(0.0),
      nombresVertices(),
      indicePorNombre(),
      aristas(),
      inicioSugerido(),
      finSugerido()
{}

size_t DatasetGrafo::obtenerOCrearVertice(const string &nombre) {
    auto it = indicePorNombre.find(nombre);
    if (it != indicePorNombre.end()) {
        return it->second;
    }
    const size_t idx = nombresVertices.size();
    nombresVertices.push_back(nombre);
    indicePorNombre.emplace(nombre, idx);
    return idx;
}

bool DatasetGrafo::cargarDesdeArchivo(const string &ruta, string &error) {
    if (ruta.empty()) {
        error = "La ruta del dataset está vacía.";
        return false;
    }

    std::ifstream archivo(ruta);
    if (!archivo.is_open()) {
        error = "No se pudo abrir el dataset para lectura.";
        return false;
    }

    archivo.imbue(std::locale::classic());
    const auto tInicio = std::chrono::steady_clock::now();

    DatasetGrafo nuevo;
    nuevo.rutaArchivo = ruta;

    enum class TipoFormato { Desconocido, Grafinador, Dimacs, ListaAristas };
    TipoFormato formato = TipoFormato::Desconocido;

    std::vector<string> lineasPendientesC;
    std::vector<string> primeraLineaGenerica;
    bool pendientePrimeraGenerica = false;
    bool primeraGenericaResuelta = false;

    std::optional<size_t> inicioGrafIdx;
    std::optional<size_t> finGrafIdx;

    auto procesarLineaGenerica = [&](const std::vector<string> &tokens, size_t numLinea) -> bool {
        if (tokens.size() < 2) {
            error = "Línea de arista incompleta en la línea " + std::to_string(numLinea) + ".";
            return false;
        }

        float peso = 1.0f;
        if (tokens.size() >= 3) {
            if (!parsearFloatExacto(tokens[2], peso)) {
                error = "Peso inválido en la línea " + std::to_string(numLinea) + ".";
                return false;
            }
        }

        const size_t u = nuevo.obtenerOCrearVertice(tokens[0]);
        const size_t v = nuevo.obtenerOCrearVertice(tokens[1]);
        nuevo.aristas.push_back({u, v, peso});
        return true;
    };

    auto procesarEntradaListaAristas = [&](const string &lineaCruda, size_t numLinea) -> bool {
        const auto tokens = tokenizarLineaDataset(lineaCruda);
        if (tokens.empty()) { return true; }

        if (!primeraGenericaResuelta) {
            if (!pendientePrimeraGenerica) {
                // Cabecera CSV/TSV con 3+ columnas cuyo peso no es numérico (ej. source,target,weight)
                if (tokens.size() >= 3) {
                    float pesoPrueba = 0.0f;
                    if (!parsearFloatExacto(tokens[2], pesoPrueba)) {
                        primeraGenericaResuelta = true;
                        return true;
                    }
                    primeraGenericaResuelta = true;
                    return procesarLineaGenerica(tokens, numLinea);
                }

                // Línea de 2 tokens: puede ser cabecera <N> <M>, cabecera CSV (u,v) o primera arista sin peso
                if (tokens.size() == 2) {
                    primeraLineaGenerica = tokens;
                    pendientePrimeraGenerica = true;
                    return true;
                }

                // Línea inicial con 1 solo entero (ej. número de vértices N)
                size_t nSolo = 0;
                if (tokens.size() == 1 && parsearEnteroNoNegativo(tokens[0], nSolo)) {
                    nuevo.nombresVertices.reserve(nSolo);
                    nuevo.indicePorNombre.reserve(nSolo);
                    primeraGenericaResuelta = true;
                    return true;
                }

                error = "Línea mal formada en la línea " + std::to_string(numLinea) + ".";
                return false;
            } else {
                primeraGenericaResuelta = true;
                pendientePrimeraGenerica = false;

                size_t nCab = 0;
                size_t mCab = 0;
                const bool primeraEsDosEnteros =
                    parsearEnteroNoNegativo(primeraLineaGenerica[0], nCab) &&
                    parsearEnteroNoNegativo(primeraLineaGenerica[1], mCab);

                size_t uPrueba = 0;
                size_t vPrueba = 0;
                const bool actualTieneNodosNumericos =
                    tokens.size() >= 2 &&
                    parsearEnteroNoNegativo(tokens[0], uPrueba) &&
                    parsearEnteroNoNegativo(tokens[1], vPrueba);

                float pesoPrueba = 0.0f;
                const bool actualTienePeso =
                    tokens.size() >= 3 && parsearFloatExacto(tokens[2], pesoPrueba);

                if (primeraEsDosEnteros && actualTienePeso) {
                    // La primera línea era una cabecera "<N> <M>"
                    nuevo.nombresVertices.reserve(nCab);
                    nuevo.indicePorNombre.reserve(nCab);
                    nuevo.aristas.reserve(mCab);
                } else if (!primeraEsDosEnteros && actualTieneNodosNumericos) {
                    // La primera línea era una cabecera de columnas (ej. "origen,destino")
                } else {
                    if (!procesarLineaGenerica(primeraLineaGenerica, numLinea - 1)) {
                        return false;
                    }
                }

                return procesarLineaGenerica(tokens, numLinea);
            }
        }

        return procesarLineaGenerica(tokens, numLinea);
    };

    string linea;
    size_t numLinea = 0;

    while (std::getline(archivo, linea)) {
        numLinea++;
        const string limpia = recortarTexto(linea);
        if (esLineaComentarioGenerico(limpia)) { continue; }

        if (formato == TipoFormato::Desconocido) {
            std::istringstream ss(limpia);
            ss.imbue(std::locale::classic());
            string primero;
            ss >> primero;

            if (primero == "GRAFINADOR") {
                int version = 0;
                if (!(ss >> version) || version != 1) {
                    error = "Versión de archivo .graf no soportada.";
                    return false;
                }
                formato = TipoFormato::Grafinador;
                nuevo.formatoDetectado = "Grafinador (.graf)";
                continue;
            }

            if (primero == "c") {
                lineasPendientesC.push_back(limpia);
                continue;
            }

            if (primero == "p") {
                string subtipo;
                size_t nDimacs = 0;
                size_t mDimacs = 0;
                if (ss >> subtipo >> nDimacs >> mDimacs) {
                    formato = TipoFormato::Dimacs;
                    nuevo.formatoDetectado = "DIMACS (" + subtipo + ")";
                    nuevo.nombresVertices.reserve(nDimacs);
                    nuevo.indicePorNombre.reserve(nDimacs);
                    nuevo.aristas.reserve(mDimacs);
                    lineasPendientesC.clear();
                    continue;
                }
            }

            if ((primero == "a" || primero == "e") && !lineasPendientesC.empty()) {
                formato = TipoFormato::Dimacs;
                nuevo.formatoDetectado = "DIMACS";
                lineasPendientesC.clear();
            } else {
                formato = TipoFormato::ListaAristas;
                nuevo.formatoDetectado = "Lista de aristas";
                for (const auto &pend : lineasPendientesC) {
                    if (!procesarEntradaListaAristas(pend, numLinea)) { return false; }
                }
                lineasPendientesC.clear();
            }
        }

        if (formato == TipoFormato::Grafinador) {
            std::istringstream ss(limpia);
            ss.imbue(std::locale::classic());
            string tipo;
            ss >> tipo;

            if (tipo == "V") {
                float x = 0.0f;
                float y = 0.0f;
                string nombre;
                if (!(ss >> x >> y >> std::quoted(nombre))) {
                    error = "Vértice mal formado en la línea " + std::to_string(numLinea) + ".";
                    return false;
                }
                const size_t idx = nuevo.nombresVertices.size();
                nuevo.nombresVertices.push_back(nombre);
                nuevo.indicePorNombre.emplace(nombre, idx);

            } else if (tipo == "A") {
                size_t u = 0;
                size_t v = 0;
                float peso = 1.0f;
                if (!(ss >> u >> v >> peso)) {
                    error = "Arista mal formada en la línea " + std::to_string(numLinea) + ".";
                    return false;
                }
                nuevo.aristas.push_back({u, v, peso});

            } else if (tipo == "INICIO") {
                size_t idx = 0;
                if (ss >> idx) { inicioGrafIdx = idx; }
            } else if (tipo == "FIN") {
                size_t idx = 0;
                if (ss >> idx) { finGrafIdx = idx; }
            }

        } else if (formato == TipoFormato::Dimacs) {
            std::istringstream ss(limpia);
            ss.imbue(std::locale::classic());
            string tipo;
            ss >> tipo;

            if (tipo == "c" || tipo == "p") { continue; }

            if (tipo == "a" || tipo == "e") {
                string uStr, vStr;
                float peso = 1.0f;
                if (!(ss >> uStr >> vStr)) {
                    error = "Arco DIMACS mal formado en la línea " + std::to_string(numLinea) + ".";
                    return false;
                }
                string pesoStr;
                if (ss >> pesoStr) {
                    if (!parsearFloatExacto(pesoStr, peso)) {
                        error = "Peso DIMACS inválido en la línea " + std::to_string(numLinea) + ".";
                        return false;
                    }
                }
                const size_t u = nuevo.obtenerOCrearVertice(uStr);
                const size_t v = nuevo.obtenerOCrearVertice(vStr);
                nuevo.aristas.push_back({u, v, peso});
            }

        } else if (formato == TipoFormato::ListaAristas) {
            if (!procesarEntradaListaAristas(limpia, numLinea)) {
                return false;
            }
        }
    }

    if (pendientePrimeraGenerica) {
        if (!procesarLineaGenerica(primeraLineaGenerica, numLinea)) {
            return false;
        }
    }

    if (formato == TipoFormato::Grafinador) {
        for (const auto &a : nuevo.aristas) {
            if (a.origen >= nuevo.nombresVertices.size() || a.destino >= nuevo.nombresVertices.size()) {
                error = "El archivo .graf contiene índices de vértice fuera de rango.";
                return false;
            }
        }
        if (inicioGrafIdx && *inicioGrafIdx < nuevo.nombresVertices.size()) {
            nuevo.inicioSugerido = nuevo.nombresVertices[*inicioGrafIdx];
        }
        if (finGrafIdx && *finGrafIdx < nuevo.nombresVertices.size()) {
            nuevo.finSugerido = nuevo.nombresVertices[*finGrafIdx];
        }
    }

    if (nuevo.nombresVertices.empty()) {
        error = "No se encontraron vértices ni aristas válidos en el archivo.";
        return false;
    }

    const auto tFin = std::chrono::steady_clock::now();
    nuevo.tiempoCargaMs = std::chrono::duration<double, std::milli>(tFin - tInicio).count();
    nuevo.cargado = true;

    *this = std::move(nuevo);
    error.clear();
    return true;
}

DatasetGrafo::ResultadoDataset DatasetGrafo::calcularRutaOptima(
    const string &nombreInicio,
    const string &nombreFin,
    bool noDirigido
) const {
    ResultadoDataset res;
    res.calculado = true;
    res.nombreInicio = recortarTexto(nombreInicio);
    res.nombreFin = recortarTexto(nombreFin);

    if (!cargado) {
        res.mensajeError = "No hay ningún dataset cargado.";
        return res;
    }

    const auto itInicio = indicePorNombre.find(res.nombreInicio);
    if (itInicio == indicePorNombre.end()) {
        res.mensajeError = "El vértice de inicio '" + res.nombreInicio + "' no existe en el dataset.";
        return res;
    }

    const auto itFin = indicePorNombre.find(res.nombreFin);
    if (itFin == indicePorNombre.end()) {
        res.mensajeError = "El vértice de fin '" + res.nombreFin + "' no existe en el dataset.";
        return res;
    }

    const size_t origen = itInicio->second;
    const size_t destino = itFin->second;
    const size_t n = nombresVertices.size();

    if (origen == destino) {
        res.encontrada = true;
        res.nombresCamino.push_back(nombresVertices[origen]);
        res.pesoTotal = 0.0;
        return res;
    }

    std::vector<std::vector<std::pair<size_t, float>>> adyacencia(n);
    for (const auto &a : aristas) {
        if (!std::isfinite(a.peso) || a.peso < 0.0f) {
            res.mensajeError = "El dataset contiene aristas con peso negativo; Dijkstra requiere pesos >= 0.";
            return res;
        }
        if (a.origen >= n || a.destino >= n) { continue; }

        adyacencia[a.origen].push_back({a.destino, a.peso});
        if (noDirigido && a.origen != a.destino) {
            adyacencia[a.destino].push_back({a.origen, a.peso});
        }
    }

    const auto tInicio = std::chrono::steady_clock::now();

    const double INF = std::numeric_limits<double>::infinity();
    const size_t SIN_PREVIO = std::numeric_limits<size_t>::max();

    std::vector<double> dist(n, INF);
    std::vector<size_t> prev(n, SIN_PREVIO);
    std::vector<float> pesoPrev(n, 0.0f);

    using Estado = std::pair<double, size_t>;
    std::priority_queue<Estado, std::vector<Estado>, std::greater<Estado>> cola;

    dist[origen] = 0.0;
    cola.push({0.0, origen});

    while (!cola.empty()) {
        const auto [d, u] = cola.top();
        cola.pop();

        if (d > dist[u]) { continue; }
        if (u == destino) { break; }

        for (const auto &[v, w] : adyacencia[u]) {
            const double nuevaDist = d + static_cast<double>(w);
            if (nuevaDist < dist[v]) {
                dist[v] = nuevaDist;
                prev[v] = u;
                pesoPrev[v] = w;
                cola.push({nuevaDist, v});
            }
        }
    }

    const auto tFin = std::chrono::steady_clock::now();
    res.tiempoCalculoMs = std::chrono::duration<double, std::milli>(tFin - tInicio).count();

    if (!std::isfinite(dist[destino])) {
        res.encontrada = false;
        return res;
    }

    std::vector<size_t> caminoVertices;
    std::vector<float> caminoPesos;

    size_t actual = destino;
    while (actual != origen) {
        caminoVertices.push_back(actual);
        if (prev[actual] == SIN_PREVIO) {
            res.encontrada = false;
            return res;
        }
        caminoPesos.push_back(pesoPrev[actual]);
        actual = prev[actual];
    }
    caminoVertices.push_back(origen);

    std::reverse(caminoVertices.begin(), caminoVertices.end());
    std::reverse(caminoPesos.begin(), caminoPesos.end());

    res.nombresCamino.reserve(caminoVertices.size());
    for (size_t idx : caminoVertices) {
        res.nombresCamino.push_back(nombresVertices[idx]);
    }
    res.pesosCamino = std::move(caminoPesos);
    res.pesoTotal = (dist[destino] == 0.0) ? 0.0 : dist[destino];
    res.encontrada = true;

    return res;
}

bool DatasetGrafo::estaCargado() const { return cargado; }
const string &DatasetGrafo::obtenerRuta() const { return rutaArchivo; }
const string &DatasetGrafo::obtenerFormato() const { return formatoDetectado; }
double DatasetGrafo::obtenerTiempoCargaMs() const { return tiempoCargaMs; }
size_t DatasetGrafo::numVertices() const { return nombresVertices.size(); }
size_t DatasetGrafo::numAristas() const { return aristas.size(); }
const std::vector<string> &DatasetGrafo::obtenerNombresVertices() const { return nombresVertices; }
const std::optional<string> &DatasetGrafo::obtenerInicioSugerido() const { return inicioSugerido; }
const std::optional<string> &DatasetGrafo::obtenerFinSugerido() const { return finSugerido; }