#ifndef GRAFO_HPP
#define GRAFO_HPP

#include <vector>
#include <string>
#include <optional>
#include <unordered_map>

#include "imgui.h"


namespace inador {


/// @brief Un grafo.
class Grafo {
    
    public:
    /// @brief Resultado del cálculo de la ruta óptima (Dijkstra) entre inicio y fin.
    struct ResultadoRuta {
        bool calculada = false;
        bool encontrada = false;
        std::string nombreInicio;
        std::string nombreFin;
        std::vector<std::string> nombresCamino;
        std::vector<float> pesosCamino;
        double pesoTotal = 0.0;
        std::string mensajeError;
    };

  private:
    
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

    /// @brief Geometría (en coordenadas virtuales) de una arista como curva de Bézier cuadrática.
    struct CurvaArista {
        ImVec2 p0, p1, p2;
        bool esCurva;
    };

    /// @brief Geometría (en coordenadas virtuales) de la etiqueta de peso de una arista.
    struct CajaPeso {
        ImVec2 centro;
        ImVec2 mitadTamano;
        float altoTexto;
        float anchoTexto;
        std::string texto;
        bool visible;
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

    /// @brief Índice de la arista cuyo peso se está editando actualmente, si la hay.
    std::optional<size_t> aristaEditandoPeso;

    /// @brief Valor temporal del peso mientras se edita en el popup.
    float pesoEnEdicion;

    /// @brief Indica que debe abrirse el popup de edición de peso en el siguiente dibujado.
    bool solicitarPopupPeso;

    /// @brief Indica que el campo de entrada del popup de peso debe recibir foco inicial.
    bool enfocarInputPeso;

    /// @brief Mensaje de validación mostrado si el peso introducido no es válido.
    std::string errorPeso;

    /// @brief Indica si el resalte de la ruta óptima está activo en el lienzo.
    bool rutaResaltadaActiva;

    /// @brief Máscara de vértices que pertenecen a la ruta óptima calculada.
    std::vector<bool> verticesEnRuta;

    /// @brief Máscara de aristas que pertenecen a la ruta óptima calculada.
    std::vector<bool> aristasEnRuta;

    /// @brief Último resultado calculado por el algoritmo de Dijkstra.
    ResultadoRuta resultadoRuta;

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

    /// @brief Calcula los puntos de la curva de Bézier de una arista, separándola si comparte extremos con otras.
    /// @param aristaIdx El índice de la arista.
    /// @return Los puntos de control (virtuales) de la curva y si tiene curvatura.
    CurvaArista calcularCurvaArista(size_t aristaIdx) const;

    /// @brief Dibuja una arista.
    /// @param drawList La lista de dibujar.
    /// @param aristaIdx El índice de la arista.
    ///
    /// Si el índice es inválido, no hace nada.
    void dibujarArista(ImDrawList *drawList, size_t aristaIdx);

    /// @brief Calcula la posición y caja delimitadora (virtual) de la etiqueta de peso de una arista.
    /// @param aristaIdx El índice de la arista.
    /// @return La geometría y texto formateado de la etiqueta de peso.
    CajaPeso calcularCajaPeso(size_t aristaIdx) const;

    /// @brief Dibuja la etiqueta con el peso sobre una arista.
    /// @param drawList La lista de dibujado.
    /// @param aristaIdx El índice de la arista.
    void dibujarPesoArista(ImDrawList *drawList, size_t aristaIdx);

    /// @brief Gestiona el popup para editar el peso de la arista activa.
    void dibujarPopupPeso();

    /// @brief Devuelve el índice de la arista cuya etiqueta de peso está bajo el ratón, si la hay.
    /// @return El índice de la arista correspondiente.
    std::optional<size_t> seleccionarPesoArista() const;

    /// @brief Comprueba si un vértice debe resaltarse como parte de la ruta óptima.
    bool esVerticeEnRuta(size_t verticeIdx) const;

    /// @brief Comprueba si una arista debe resaltarse como parte de la ruta óptima.
    bool esAristaEnRuta(size_t aristaIdx) const;

    /// @brief Recalcula o invalida la ruta óptima si el resalte está activo tras editar el grafo.
    void actualizarRutaSiActiva();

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

    /// @brief Inicia la edición del peso si la posición virtual cae sobre la etiqueta de alguna arista.
    /// @param pos Posición virtual del doble clic.
    /// @return true si se inició la edición de un peso, false en caso contrario.
    bool iniciarEdicionPeso(ImVec2 pos);

    /// @brief Calcula la ruta más rápida entre inicio y fin con Dijkstra y activa su resalte.
    void rutaMasRapida();

    /// @brief Desactiva y limpia el resalte visual de la ruta óptima en el lienzo.
    void limpiarRutaOptima();

    /// @brief Devuelve el último resultado calculado por rutaMasRapida().
    /// @return Referencia constante a la estructura ResultadoRuta.
    const ResultadoRuta &obtenerResultadoRuta() const;

    /// @brief Comprueba si el elemento seleccionado actualmente es un vértice válido.
    /// @return true si hay un vértice seleccionado, false en caso contrario.
    bool hayVerticeSeleccionado() const;

    /// @brief Comprueba si el grafo tiene definidos tanto el vértice de inicio como el de fin.
    /// @return true si existen ambos vértices, false en caso contrario.
    bool hayInicioYFin() const;

    /// @brief Establece el vértice seleccionado como inicio, o lo desmarca si ya lo era.
    void establecerInicio();

    /// @brief Establece el vértice seleccionado como fin, o lo desmarca si ya lo era.
    void establecerFin();

    /// @brief Datos compactados de la matriz de adyacencia ponderada del grafo (sin huecos vacíos).
    struct MatrizAdyacencia {
        std::vector<std::string> nombres;
        std::vector<std::vector<std::optional<float>>> matriz;
    };

    /// @brief Construye la matriz de adyacencia ponderada (origen x destino) del grafo actual.
    /// @return Una estructura MatrizAdyacencia con los nombres de vértices y el peso mínimo de cada conexión.
    MatrizAdyacencia obtenerMatrizAdyacencia() const;

        /// ====================================================================================================
    /// FORMATO DE ARCHIVO DE GRAFO (.graf) - VERSIÓN 1
    /// ====================================================================================================
    ///
    /// Archivo de texto plano con separador decimal '.' (locale C/classic).
    /// Las líneas vacías y las que empiezan por '#' se ignoran.
    ///
    /// Cabecera obligatoria (primera línea no vacía):
    ///   GRAFINADOR 1
    ///
    /// Registros:
    ///   V <x> <y> "<nombre>"       -> Vértice en coordenadas VIRTUALES (float, float) y nombre entre comillas.
    ///                                 El orden de aparición define su índice compactado (0, 1, ..., N-1).
    ///   A <origen> <destino> <peso> -> Arista dirigida entre índices de vértice (size_t, size_t) y peso (float).
    ///                                 No se permiten bucles (origen == destino) ni índices fuera de rango.
    ///   INICIO <idx>               -> (Opcional) Índice del vértice marcado como inicio.
    ///   FIN <idx>                  -> (Opcional) Índice del vértice marcado como fin (distinto de INICIO).
    ///
    /// Ejemplo:
    ///   GRAFINADOR 1
    ///   # Vértices
    ///   V 120.5 -45 "A0"
    ///   V 310 80.25 "B0"
    ///   # Aristas
    ///   A 0 1 1
    ///   # Ruta
    ///   INICIO 0
    ///   FIN 1
    /// ====================================================================================================

    /// @brief Guarda el grafo actual en un archivo de texto (en coordenadas virtuales).
    /// @param ruta Ruta del archivo de destino.
    /// @param error Mensaje descriptivo si ocurre algún fallo.
    /// @return true si se guardó correctamente, false en caso contrario.
    bool guardarEnArchivo(const std::string &ruta, std::string &error) const;

    /// @brief Carga un grafo desde un archivo de texto, reemplazando el actual si la lectura es válida.
    /// @param ruta Ruta del archivo de origen.
    /// @param error Mensaje descriptivo si ocurre algún fallo.
    /// @return true si se cargó correctamente, false en caso contrario.
    bool cargarDesdeArchivo(const std::string &ruta, std::string &error);

};

/// @brief Grafo ligero en memoria para analizar datasets grandes sin renderizarlos en el lienzo.
class DatasetGrafo {
  public:
    struct AristaRaw {
        size_t origen;
        size_t destino;
        float peso;
    };

    struct ResultadoDataset {
        bool calculado = false;
        bool encontrada = false;
        std::string nombreInicio;
        std::string nombreFin;
        std::vector<std::string> nombresCamino;
        std::vector<float> pesosCamino;
        double pesoTotal = 0.0;
        double tiempoCalculoMs = 0.0;
        std::string mensajeError;
    };

  private:
    bool cargado;
    std::string rutaArchivo;
    std::string formatoDetectado;
    double tiempoCargaMs;
    std::vector<std::string> nombresVertices;
    std::unordered_map<std::string, size_t> indicePorNombre;
    std::vector<AristaRaw> aristas;
    std::optional<std::string> inicioSugerido;
    std::optional<std::string> finSugerido;

    size_t obtenerOCrearVertice(const std::string &nombre);

  public:
    DatasetGrafo();

    /// @brief Carga un dataset (.graf, DIMACS o lista de aristas TXT/CSV) solo en memoria.
    bool cargarDesdeArchivo(const std::string &ruta, std::string &error);

    /// @brief Ejecuta Dijkstra (SSSP) entre los nombres de vértice indicados.
    ResultadoDataset calcularRutaOptima(
        const std::string &nombreInicio,
        const std::string &nombreFin,
        bool noDirigido
    ) const;

    bool estaCargado() const;
    const std::string &obtenerRuta() const;
    const std::string &obtenerFormato() const;
    double obtenerTiempoCargaMs() const;
    size_t numVertices() const;
    size_t numAristas() const;
    const std::vector<std::string> &obtenerNombresVertices() const;
    const std::optional<std::string> &obtenerInicioSugerido() const;
    const std::optional<std::string> &obtenerFinSugerido() const;
};

}

#endif
