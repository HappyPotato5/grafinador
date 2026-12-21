#ifndef GRAFO_HPP
#define GRAFO_HPP

#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "imgui.h"

namespace inador {

/// @brief Un grafo.
class Grafo {
   public:
    /// @brief Resultado del cálculo de la ruta óptima (Dijkstra) entre inicio y
    /// fin.
    struct ResultadoRuta {
        /// @brief Si se llegó a calcular (false si faltan inicio o fin, o los
        /// datos no eran válidos).
        bool calculada = false;

        /// @brief Si existe una ruta entre inicio y fin.
        bool encontrada = false;

        /// @brief Nombre del vértice de inicio.
        std::string nombreInicio;

        /// @brief Nombre del vértice de fin.
        std::string nombreFin;

        /// @brief Nombres de los vértices del camino, de inicio a fin.
        std::vector<std::string> nombresCamino;

        /// @brief Pesos de las aristas del camino, en orden.
        std::vector<float> pesosCamino;

        /// @brief Suma de los pesos del camino.
        double pesoTotal = 0.0;

        /// @brief Descripción del problema si no se pudo calcular.
        std::string mensajeError;
    };

   private:
    /// @brief Un vértice.
    struct Vertice {
        /// @brief Posición (virtual) del centro del vértice.
        ImVec2 pos;

        /// @brief Vértices desde los que llega una arista a este (uno por
        /// arista).
        std::vector<size_t> entrantes;

        /// @brief Vértices a los que llega una arista desde este (uno por
        /// arista).
        std::vector<size_t> salientes;

        /// @brief Nombre mostrado dentro del vértice.
        std::string nombre;

        /// @brief Crea un vértice sin aristas en la posición dada.
        Vertice(ImVec2 posicionVirtual);
    };

    /// @brief Una arista.
    struct Arista {
        /// @brief Índices de los vértices de origen y de destino. Son iguales
        /// en una arista circular.
        size_t inicio, fin;

        /// @brief Peso de la arista.
        float peso{1.0F};

        /// @brief Crea una arista con el peso por defecto.
        Arista(size_t inicio, size_t fin);
    };

    /// @brief Datos leídos de un archivo .graf antes de validarlos.
    struct DatosCarga {
        /// @brief Vértices leídos.
        std::vector<Vertice> vertices;

        /// @brief Aristas leídas.
        std::vector<Arista> aristas;

        /// @brief Índice del vértice de inicio, si lo hay.
        std::optional<size_t> inicio;

        /// @brief Índice del vértice de fin, si lo hay.
        std::optional<size_t> fin;

        /// @brief Si el grafo leído es dirigido.
        bool dirigido{true};
    };

    /// @brief Procesa una línea de un .graf; false (y error) si es inválida.
    static bool procesarLineaGraf(const std::string& tipo,
                                  std::istringstream& flujo, size_t numLinea,
                                  DatosCarga& datos, std::string& error);

    /// @brief Valida y aplica el peso editado; cierra el popup si es válido.
    void confirmarPeso();

    /// @brief Valida índices y vértices de inicio/fin de los datos leídos.
    static bool validarDatosCarga(const DatosCarga& datos, std::string& error);

    /// @brief Un elemento que puede ser una arista o un vertice.
    struct Elemento {
        /// @brief true si es un vértice, false si es una arista.
        bool esVertice;

        /// @brief Índice del elemento en vertices o en aristas, según
        /// esVertice.
        size_t indice;
    };

    /// @brief Geometría (en coordenadas virtuales) de una arista como curva de
    /// Bézier cuadrática.
    struct CurvaArista {
        /// @brief Puntos de la curva: inicio, control y fin. Si no es curva, p1
        /// es el punto medio.
        ImVec2 p0, p1, p2;

        /// @brief false si la arista es un segmento recto.
        bool esCurva;
    };

    /// @brief Geometría (en coordenadas virtuales) de una arista circular (de
    /// un vértice a sí mismo).
    ///
    /// Es un arco de circunferencia que sale y vuelve al vértice (de anguloIni
    /// a anguloFin, en sentido creciente). Varios bucles del mismo vértice se
    /// anidan, cada uno más grande que el anterior.
    struct Bucle {
        /// @brief Centro de la circunferencia del bucle.
        ImVec2 centro;

        /// @brief Radio de la circunferencia del bucle.
        float radio;

        /// @brief Ángulos (rad) en los que el arco empieza y acaba, en el borde
        /// del vértice. La flecha está en anguloFin.
        float anguloIni, anguloFin;

        /// @brief Punto del arco más alejado del vértice.
        ImVec2 exterior;
    };

    /// @brief Geometría (en coordenadas virtuales) de la etiqueta de peso de
    /// una arista.
    struct CajaPeso {
        /// @brief Centro de la caja.
        ImVec2 centro;

        /// @brief Mitad del ancho y del alto de la caja.
        ImVec2 mitadTamano;

        /// @brief Alto del texto.
        float altoTexto;

        /// @brief Ancho del texto.
        float anchoTexto;

        /// @brief El peso formateado.
        std::string texto;

        /// @brief false si la arista es demasiado corta para mostrar su peso.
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

    /// @brief El elemento sobre el que se encuentra el ratón en este momento,
    /// si lo hay.
    std::optional<Elemento> elementoHover;

    /// @brief Todos los vértices del grafo.
    ///
    /// Cada índice de un vértice, es un índice de esta lista. Ese índice se
    /// corresponde a una celda que puede o no contener un vértice.
    ///
    /// Esto se hace para que al eliminar un vértice, no se desplacen el resto y
    /// cambien sus índices, invalidando un montón de índices.
    std::vector<std::optional<Vertice>> vertices;

    /// @brief Todas las aristas del grafo.
    ///
    /// Cada índice de una arista, es un índice de esta lista. Ese índice se
    /// corresponde a una celda que puede o no contener una arista.
    ///
    /// Esto se hace para que al eliminar una arista, no se desplacen el resto y
    /// cambien sus índices, invalidando un montón de índices.
    std::vector<std::optional<Arista>> aristas;

    /// @brief Stack de índices de vértice, que son celdas vacías. Se consumen
    /// al añadir un vértice.
    std::vector<size_t> verticesVacios;

    /// @brief Stack de índices de arista, que son celdas vacías. Se consumen al
    /// añadir una arista.
    std::vector<size_t> aristasVacias;

    /// @brief La posición (virtual) actual del ratón.
    ImVec2 mousePos;

    /// @brief Índice de la arista cuyo peso se está editando actualmente, si la
    /// hay.
    std::optional<size_t> aristaEditandoPeso;

    /// @brief Valor temporal del peso mientras se edita en el popup.
    float pesoEnEdicion{1.0F};

    /// @brief Indica que debe abrirse el popup de edición de peso en el
    /// siguiente dibujado.
    bool solicitarPopupPeso{false};

    /// @brief Indica que el campo de entrada del popup de peso debe recibir
    /// foco inicial.
    bool enfocarInputPeso{false};

    /// @brief Mensaje de validación mostrado si el peso introducido no es
    /// válido.
    std::string errorPeso;

    /// @brief Indica si el resalte de la ruta óptima está activo en el lienzo.
    bool rutaResaltadaActiva{false};

    /// @brief Máscara de vértices que pertenecen a la ruta óptima calculada.
    std::vector<bool> verticesEnRuta;

    /// @brief Máscara de aristas que pertenecen a la ruta óptima calculada.
    std::vector<bool> aristasEnRuta;

    /// @brief Último resultado calculado por el algoritmo de Dijkstra.
    ResultadoRuta resultadoRuta;

    /// @brief Si el grafo es dirigido. Si no lo es, las aristas se pueden
    /// recorrer en ambos sentidos y no se dibujan con flecha.
    bool dirigido{true};

    /// @brief Vacía el grafo y todo su estado de edición (selección,
    /// inicio/fin, popups...).
    void reiniciar();

    /// @brief Carga un archivo con DatasetGrafo (DIMACS, lista de aristas...) y
    /// lo dibuja con una distribución automática.
    /// @param ruta Ruta del archivo.
    /// @param error Mensaje descriptivo si ocurre algún fallo, incluido que el
    /// grafo sea demasiado grande para dibujarlo.
    /// @return true si se cargó correctamente, false en caso contrario.
    bool cargarDesdeDataset(const std::string& ruta, std::string& error);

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
    void dibujarVertice(ImDrawList* drawList, size_t verticeIdx);

    /// @brief Calcula los puntos de la curva de Bézier de una arista,
    /// separándola si comparte extremos con otras.
    /// @param aristaIdx El índice de la arista.
    /// @return Los puntos de control (virtuales) de la curva y si tiene
    /// curvatura.
    [[nodiscard]] CurvaArista calcularCurvaArista(size_t aristaIdx) const;

    /// @brief Calcula la geometría de una arista circular. Varios bucles del
    /// mismo vértice se reparten alrededor de él.
    /// @param aristaIdx El índice de la arista (debe ser circular).
    [[nodiscard]] Bucle calcularBucle(size_t aristaIdx) const;

    /// @brief Dibuja una arista.
    /// @param drawList La lista de dibujar.
    /// @param aristaIdx El índice de la arista.
    ///
    /// Si el índice es inválido, no hace nada.
    void dibujarArista(ImDrawList* drawList, size_t aristaIdx);

    /// @brief Calcula la posición y caja delimitadora (virtual) de la etiqueta
    /// de peso de una arista.
    /// @param aristaIdx El índice de la arista.
    /// @return La geometría y texto formateado de la etiqueta de peso.
    [[nodiscard]] CajaPeso calcularCajaPeso(size_t aristaIdx) const;

    /// @brief Dibuja la etiqueta con el peso sobre una arista.
    /// @param drawList La lista de dibujado.
    /// @param aristaIdx El índice de la arista.
    void dibujarPesoArista(ImDrawList* drawList, size_t aristaIdx);

    /// @brief Gestiona el popup para editar el peso de la arista activa.
    void dibujarPopupPeso();

    /// @brief Devuelve el índice de la arista cuya etiqueta de peso está bajo
    /// el ratón, si la hay.
    /// @return El índice de la arista correspondiente.
    [[nodiscard]] std::optional<size_t> seleccionarPesoArista() const;

    /// @brief Comprueba si un vértice debe resaltarse como parte de la ruta
    /// óptima.
    [[nodiscard]] bool esVerticeEnRuta(size_t verticeIdx) const;

    /// @brief Comprueba si una arista debe resaltarse como parte de la ruta
    /// óptima.
    [[nodiscard]] bool esAristaEnRuta(size_t aristaIdx) const;

    /// @brief Recalcula o invalida la ruta óptima si el resalte está activo
    /// tras editar el grafo.
    void actualizarRutaSiActiva();

    /// @brief Selecciona (y devuelve) un vértice, si es que el ratón se
    /// encuentra encima de un vértice.
    /// @return El índice del vértice seleccionado.
    [[nodiscard]] std::optional<size_t> seleccionarVertice() const;

    /// @brief Selecciona (y devuelve) una arista, si es que el ratón se
    /// encuentra encima de una arista.
    /// @return El índice de la arista seleccionada.
    [[nodiscard]] std::optional<size_t> seleccionarArista() const;

   public:
    /// @brief Construye un nuevo grafo vacío.
    Grafo();

    /// @brief Dibuja el grafo.
    void dibujar();

    /// @brief Añade un vértice en la posición proporcionada, y lo selecciona.
    /// @attention La posición debe ser virtual.
    /// @param pos la posición virtual en la que crear el vértice.
    void addVertex(ImVec2 pos);

    /// @brief Establece el nodo sobre el que se encuentra el ratón en ese
    /// momento como el inicio de una nueva arista.
    /// @return true si se ha empezado una arista, false si no.
    bool iniciarArista();

    /// @brief Establece el nodo sobre el que se encuentra el ratón en ese
    /// momento como el fin de una nueva arista.
    /// @return true si se ha creado una arista, false si no.
    bool acabarArista();

    /// @brief Elimina el vértice o arista seleccionados actualmente.
    void eliminar();

    /// @brief Actualiza la posición del ratón almacenada a la proporcionada.
    /// @param pos la nueva posición (virtual) del ratón en este momento.
    /// @attention La posición debe ser virtual.
    /// @return true si el raton se encuentra sobre algún vertice o arista,
    /// falso si no.
    bool hover(ImVec2 pos);

    /// @brief Selecciona el elemento sobre el cual se encuentra el ratón en
    /// este momento.
    /// @param pos la nueva posición (virtual) del ratón en este momento.
    /// @attention La posición debe ser virtual.
    /// @return true si se ha seleccionado algun vertice o arista, falso si no.
    bool seleccionar(ImVec2 pos);

    /// @brief Si hay un vértice seleccionado, lo mueve el delta especificado.
    void mover(ImVec2 delta);

    /// @brief Inicia la edición del peso si la posición virtual cae sobre la
    /// etiqueta de alguna arista.
    /// @param pos Posición virtual del doble clic.
    /// @return true si se inició la edición de un peso, false en caso
    /// contrario.
    bool iniciarEdicionPeso(ImVec2 pos);

    /// @brief Calcula la ruta más rápida entre inicio y fin con Dijkstra y
    /// activa su resalte.
    void rutaMasRapida();

    /// @brief Desactiva y limpia el resalte visual de la ruta óptima en el
    /// lienzo.
    void limpiarRutaOptima();

    /// @brief Devuelve el último resultado calculado por rutaMasRapida().
    /// @return Referencia constante a la estructura ResultadoRuta.
    [[nodiscard]] const ResultadoRuta& obtenerResultadoRuta() const;

    /// @brief Comprueba si el elemento seleccionado actualmente es un vértice
    /// válido.
    /// @return true si hay un vértice seleccionado, false en caso contrario.
    [[nodiscard]] bool hayVerticeSeleccionado() const;

    /// @brief Comprueba si el grafo tiene definidos tanto el vértice de inicio
    /// como el de fin.
    /// @return true si existen ambos vértices, false en caso contrario.
    [[nodiscard]] bool hayInicioYFin() const;

    /// @brief Indica si el grafo es dirigido.
    [[nodiscard]] bool esDirigido() const;

    /// @brief Cambia el grafo a dirigido o no dirigido, y recalcula la ruta
    /// óptima si está activa.
    void establecerDirigido(bool valor);

    /// @brief Establece el vértice seleccionado como inicio, o lo desmarca si
    /// ya lo era.
    void establecerInicio();

    /// @brief Establece el vértice seleccionado como fin, o lo desmarca si ya
    /// lo era.
    void establecerFin();

    /// @brief Datos compactados de la matriz de adyacencia ponderada del grafo
    /// (sin huecos vacíos).
    struct MatrizAdyacencia {
        /// @brief Nombres de los vértices, en el orden de filas y columnas.
        std::vector<std::string> nombres;

        /// @brief Peso de la arista de cada fila a cada columna, o vacío si no
        /// hay. Si hay varias, el menor.
        std::vector<std::vector<std::optional<float>>> matriz;
    };

    /// @brief Construye la matriz de adyacencia ponderada (origen x destino)
    /// del grafo actual.
    /// @return Una estructura MatrizAdyacencia con los nombres de vértices y el
    /// peso mínimo de cada conexión.
    [[nodiscard]] MatrizAdyacencia obtenerMatrizAdyacencia() const;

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
    ///   V <x> <y> "<nombre>"       -> Vértice en coordenadas VIRTUALES (float,
    ///   float) y nombre entre comillas.
    ///                                 El orden de aparición define su índice
    ///                                 compactado (0, 1, ..., N-1).
    ///   A <origen> <destino> <peso> -> Arista dirigida entre índices de
    ///   vértice (size_t, size_t) y peso (float).
    ///                                 Se permiten bucles (origen == destino).
    ///                                 No se permiten índices fuera de rango.
    ///   NO_DIRIGIDO                -> (Opcional) El grafo no es dirigido. Si
    ///   no aparece, es dirigido. INICIO <idx>               -> (Opcional)
    ///   Índice del vértice marcado como inicio. FIN <idx>                  ->
    ///   (Opcional) Índice del vértice marcado como fin (distinto de INICIO).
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

    /// @brief Guarda el grafo actual en un archivo de texto (en coordenadas
    /// virtuales).
    /// @param ruta Ruta del archivo de destino.
    /// @param error Mensaje descriptivo si ocurre algún fallo.
    /// @return true si se guardó correctamente, false en caso contrario.
    bool guardarEnArchivo(const std::string& ruta, std::string& error) const;

    /// @brief Carga un grafo desde un archivo de texto, reemplazando el actual
    /// si la lectura es válida.
    ///
    /// Si el archivo no es de formato .graf, se lee como dataset (DIMACS o
    /// lista de aristas) y se distribuye automáticamente, siempre que no sea
    /// demasiado grande para dibujarlo.
    /// @param ruta Ruta del archivo de origen.
    /// @param error Mensaje descriptivo si ocurre algún fallo.
    /// @return true si se cargó correctamente, false en caso contrario.
    bool cargarDesdeArchivo(const std::string& ruta, std::string& error);
};
}  // namespace inador

#endif
