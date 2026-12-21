#ifndef CONSTANTES_HPP
#define CONSTANTES_HPP

#include <cstddef>
#include <limits>
#include <numbers>

#include "imgui.h"
#include "paleta.hpp"

#undef max

namespace inador {

// ----------------------------------------------------------------------
// Temas
// ----------------------------------------------------------------------

/// @brief Nombres de los temas de la interfaz, indexados por TemaGui.
inline constexpr const char* const NOMBRES_TEMAS_GUI[3] = {"Clásico", "Oscuro",
                                                           "Claro",};

/// @brief Nombres de los temas de color, indexados por TemaColor.
inline constexpr const char* const NOMBRES_TEMAS_COLOR[12] = {
    "Azul",           "Cálido",           "Menta",         "Lavanda",
    "Rosa",           "Turquesa",         "Azul (Oscuro)", "Cálido (Oscuro)",
    "Menta (Oscuro)", "Lavanda (Oscuro)", "Rosa (Oscuro)", "Turquesa (Oscuro)",};

/// @brief El tema de color por defecto.
inline constexpr TemaColor TEMA_COLOR_POR_DEFECTO = TemaColor::LavandaOscuro;

// ----------------------------------------------------------------------
// Ventana principal y estilo
// ----------------------------------------------------------------------

/// @brief Ancho inicial de la ventana.
inline constexpr float ANCHO_VENTANA = 1280.0F;

/// @brief Alto inicial de la ventana.
inline constexpr float ALTO_VENTANA = 800.0F;

/// @brief Espera (ms) con la ventana minimizada.
inline constexpr int ESPERA_ICONIZADO_MS = 10;

/// @brief Redondeo pequeño del estilo.
inline constexpr float REDONDEO_PEQUENO = 3.0F;

/// @brief Redondeo grande del estilo.
inline constexpr float REDONDEO_GRANDE = 8.0F;

/// @brief Tamaño (px) al que se rasteriza la fuente.
inline constexpr float TAMANO_ORIGINAL_FUENTE = 100.0F;

/// @brief Tamaño inicial al que se escala la fuente.
inline constexpr float TAMANO_INICIAL_FUENTE = 20.0F;

// ----------------------------------------------------------------------
// Editor: cámara y entrada
// ----------------------------------------------------------------------

/// @brief Velocidad de zoom.
inline constexpr float ZOOM_SPEED = 0.1F;

/// @brief Zoom mínimo.
inline constexpr float ZOOM_MIN = 0.1F;

/// @brief Zoom máximo.
inline constexpr float ZOOM_MAX = 5.0F;

/// @brief Segundos de click para mover un vértice o la cámara.
inline constexpr float TIEMPO_MIN_MOVER = 0.05F;

/// @brief Divisor para hallar el centro.
inline constexpr float DIVISOR_CENTRO = 2.0F;

// ----------------------------------------------------------------------
// Matemáticas y tolerancias
// ----------------------------------------------------------------------

/// @brief Dos.
inline constexpr float DOS = 2.0F;

/// @brief Un medio.
inline constexpr float MEDIO = 0.5F;

/// @brief Tolerancia de longitud.
inline constexpr float EPS_LONGITUD = 1e-6F;

/// @brief Tolerancia de distancia.
inline constexpr float EPS_DIST = 1e-3F;

/// @brief Tolerancia de tangente.
inline constexpr float EPS_TANGENTE = 1e-4F;

/// @brief Iteraciones de búsqueda binaria sobre la curva.
inline constexpr int ITER_BUSQUEDA = 12;

// ----------------------------------------------------------------------
// Grafo: vértices
// ----------------------------------------------------------------------

/// @brief Radio de los vértices (virtual). Escalar con fuente.
inline constexpr float RADIO_VERTICE = 50.0F;

/// @brief Borde de los vértices (virtual).
inline constexpr float BORDE_VERTICE = 8.0F;

/// @brief Escala estética del texto del vértice.
inline constexpr float ESCALA_TEXTO = 0.8F;

/// @brief Lado de la caja de texto inscrita en el vértice.
inline constexpr float TAMANO_TEXTO_VERTICE =
    std::numbers::sqrt2 * RADIO_VERTICE * ESCALA_TEXTO;

/// @brief Proporción del alto del texto.
inline constexpr float ESCALA_ALTO_TEXTO = 0.65F;

/// @brief Número de letras para nombrar vértices.
inline constexpr size_t NUM_LETRAS = 26;

/// @brief Letras para nombrar vértices.
inline constexpr char LETRAS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

/// @brief Tamaño del búfer de formateo.
inline constexpr size_t TAM_BUFER = 32;

// ----------------------------------------------------------------------
// Grafo: inicio, fin y ruta
// ----------------------------------------------------------------------

/// @brief Color del indicador de inicio.
inline const ImColor COLOR_INICIO(22, 163, 74);

/// @brief Color del indicador de fin.
inline const ImColor COLOR_FIN(220, 38, 38);

/// @brief Fuente (virtual) de la etiqueta de inicio/fin.
inline constexpr float TAMANO_ETIQUETA_ROL = 22.0F;

/// @brief Engrosamiento del borde en la ruta.
inline constexpr float ESCALA_BORDE_RUTA = 1.35F;

/// @brief Escala del anillo de inicio/fin.
inline constexpr float ESCALA_ANILLO_ROL = 1.1F;

/// @brief Grosor relativo del anillo de inicio/fin.
inline constexpr float ESCALA_GROSOR_ROL = 0.7F;

// ----------------------------------------------------------------------
// Grafo: aristas
// ----------------------------------------------------------------------

/// @brief Ancho de las aristas (virtual).
inline constexpr float ANCHO_ARISTA = 8.0F;

/// @brief Separación entre aristas de la misma pareja. Escalar con fuente.
inline constexpr float SEPARACION_ARISTAS = 90.0F;

/// @brief Longitud de la punta de flecha.
inline constexpr float LARGO_FLECHA = 26.0F;

/// @brief Ancho de la punta de flecha.
inline constexpr float ANCHO_FLECHA = 22.0F;

/// @brief Segmentos para detectar hover en curvas.
inline constexpr int SEGMENTOS_DETECCION_ARISTA = 16;

/// @brief Fuente (virtual) del peso.
inline constexpr float TAMANO_PESO_ARISTA = 24.0F;

/// @brief Borde de la etiqueta de peso.
inline constexpr float BORDE_PESO_ARISTA = 3.0F;

/// @brief Ancho del campo de peso.
inline constexpr float ANCHO_INPUT_PESO = 150.0F;

// ----------------------------------------------------------------------
// Grafo: bucles
// ----------------------------------------------------------------------

/// @brief Dirección (rad) en la que sobresalen los bucles.
inline constexpr float ANGULO_BASE_BUCLE = -std::numbers::pi_v<float> / 2.0F;

/// @brief Semiángulo entre anclajes del primer bucle.
inline constexpr float SEMIANGULO_BUCLE = 0.55F;

/// @brief Separación extra de anclajes por bucle.
inline constexpr float INCREMENTO_SEMIANGULO_BUCLE = 0.1F;

/// @brief Radio del primer bucle (fracción del radio del vértice).
inline constexpr float FACTOR_RADIO_BUCLE = 0.6F;

/// @brief Aumento de radio por bucle.
inline constexpr float FACTOR_PASO_BUCLE = 0.42F;

// ----------------------------------------------------------------------
// Grafo: dibujo de datasets
// ----------------------------------------------------------------------

/// @brief Máximo de vértices dibujables.
inline constexpr size_t MAX_VERTICES_DIBUJO = 500;

/// @brief Máximo de aristas dibujables.
inline constexpr size_t MAX_ARISTAS_DIBUJO = 3000;

/// @brief Separación aproximada al distribuir.
inline constexpr float SEPARACION_DISTRIBUCION = 350.0F;

/// @brief Iteraciones de Fruchterman-Reingold.
inline constexpr int ITERACIONES = 200;

// ----------------------------------------------------------------------
// Archivos y algoritmos
// ----------------------------------------------------------------------

/// @brief Peso por defecto de una arista.
inline constexpr float PESO_DEFECTO = 1.0F;

/// @brief Versión del formato .graf.
inline constexpr int VERSION_GRAF = 1;

/// @brief Distancia infinita.
inline constexpr double INF = std::numeric_limits<double>::infinity();

/// @brief Marca de vértice sin predecesor.
inline constexpr size_t SIN_PREVIO = std::numeric_limits<size_t>::max();

// ----------------------------------------------------------------------
// Interfaz: búferes y límites
// ----------------------------------------------------------------------

/// @brief Búfer del nombre de archivo.
inline constexpr size_t TAM_NOMBRE = 256;

/// @brief Búfer de la ruta de carpeta.
inline constexpr size_t TAM_RUTA = 512;

/// @brief Búfer del nombre de vértice.
inline constexpr size_t TAM_VERTICE = 128;

/// @brief Nodos mostrados como muestra.
inline constexpr size_t LIMITE_MUESTRA = 6;

/// @brief Máximo de nodos en el texto del camino.
inline constexpr size_t MAX_NODOS_TEXTO = 30;

/// @brief Opciones de los elementos de la lista de archivos.
inline constexpr ImGuiSelectableFlags FLAGS_ITEM =
    ImGuiSelectableFlags_NoAutoClosePopups |
    ImGuiSelectableFlags_AllowDoubleClick;

// ----------------------------------------------------------------------
// Interfaz: tamaños y colores
// ----------------------------------------------------------------------

/// @brief Color de error.
inline const ImVec4 COLOR_ERROR(0.95F, 0.35F, 0.35F, 1.0F);

/// @brief Color de aviso.
inline const ImVec4 COLOR_AVISO(0.95F, 0.65F, 0.25F, 1.0F);

/// @brief Tamaño mínimo del diálogo de archivos.
inline const ImVec2 TAM_MIN_ARCHIVO(660.0F, 440.0F);

/// @brief Tamaño del diálogo de archivos.
inline const ImVec2 TAM_ARCHIVO(760.0F, 500.0F);

/// @brief Tamaño de la ventana de datasets.
inline const ImVec2 TAM_DATASET(560.0F, 440.0F);

/// @brief Tamaño mínimo de la ventana de datasets.
inline const ImVec2 TAM_MIN_DATASET(340.0F, 220.0F);

/// @brief Tamaño de la tabla de incidencia.
inline const ImVec2 TAM_INCIDENCIA(500.0F, 350.0F);

/// @brief Tamaño de la ventana de ruta.
inline const ImVec2 TAM_VENT_RUTA(420.0F, 300.0F);

/// @brief Tamaño mínimo de la ventana de ruta.
inline const ImVec2 TAM_MIN_RUTA(240.0F, 140.0F);

/// @brief Tamaño de la ventana de tema.
inline const ImVec2 TAM_TEMA(500.0F, 150.0F);

/// @brief Tamaño de la ventana de fuente.
inline const ImVec2 TAM_FUENTE(300.0F, 150.0F);

/// @brief Ancho del campo de tamaño de fuente.
inline constexpr float ANCHO_INPUT_FUENTE = 100.0F;

/// @brief Ancho del botón Ir.
inline constexpr float ANCHO_BOTON_IR = 70.0F;

}  // namespace inador

#endif
