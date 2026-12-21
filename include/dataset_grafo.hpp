#ifndef DATASET_GRAFO_HPP
#define DATASET_GRAFO_HPP

#include <filesystem>
#include <optional>
#include <sstream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace inador {

/// @brief Resultado de calcular la ruta óptima en el dataset.
struct ResultadoDataset {
    /// @brief Si se llegó a calcular (false si los datos de entrada no eran
    /// válidos).
    bool calculado = false;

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

    /// @brief Tiempo que tardó el cálculo, en milisegundos.
    double tiempoCalculoMs = 0.0;

    /// @brief Descripción del problema si no se pudo calcular.
    std::string mensajeError;
};

/// @brief Grafo ligero para analizar datasets grandes sin renderizarlos en el
/// lienzo.
class DatasetGrafo {
   public:
    /// @brief Una arista leída del dataset, con los vértices como índices de
    /// nombresVertices.
    struct AristaRaw {
        /// @brief Índice del vértice de origen.
        size_t origen;

        /// @brief Índice del vértice de destino.
        size_t destino;

        /// @brief Peso de la arista.
        float peso;
    };

   private:
    /// @brief Si hay un dataset cargado.
    bool cargado{false};

    /// @brief Ruta del archivo cargado.
    std::string rutaArchivo;

    /// @brief Formato detectado del archivo cargado.
    std::string formatoDetectado;

    /// @brief Tiempo que tardó la carga, en milisegundos.
    double tiempoCargaMs{0.0};

    /// @brief Nombre de cada vértice, en orden de aparición. Su posición es el
    /// índice del vértice.
    std::vector<std::string> nombresVertices;

    /// @brief Índice de cada vértice a partir de su nombre.
    std::unordered_map<std::string, size_t> indicePorNombre;

    /// @brief Las aristas del dataset.
    std::vector<AristaRaw> aristas;

    /// @brief Vértice de inicio guardado en el archivo, si lo había.
    std::optional<std::string> inicioSugerido;

    /// @brief Vértice de fin guardado en el archivo, si lo había.
    std::optional<std::string> finSugerido;

    /// @brief Formatos de dataset reconocidos.
    enum class TipoFormato {
        Desconocido,   ///< Aún sin detectar.
        Grafinador,    ///< Formato .graf propio.
        Dimacs,        ///< Formato DIMACS.
        ListaAristas,  ///< Lista de aristas TXT/CSV.
    };

    /// @brief Estado acumulado mientras se lee un archivo.
    struct EstadoCarga {
        /// @brief Formato detectado.
        TipoFormato formato{TipoFormato::Desconocido};

        /// @brief Si la línea de detección ya está consumida y no debe
        /// procesarse.
        bool saltar{false};

        /// @brief Líneas pendientes hasta conocer el formato.
        std::vector<std::string> pendientesC;

        /// @brief Índice del vértice de inicio, si aparece.
        std::optional<size_t> inicioIdx;

        /// @brief Índice del vértice de fin, si aparece.
        std::optional<size_t> finIdx;
    };

    /// @brief Devuelve el índice del vértice con ese nombre, creándolo si no
    /// existe.
    size_t obtenerOCrearVertice(const std::string& nombre);

    /// @brief Deduce el formato a partir de una línea; false (y error) si
    /// falla.
    bool detectarFormato(const std::string& limpia, size_t numLinea,
                         EstadoCarga& est, std::string& error);

    /// @brief Procesa una línea según el formato; false (y error) si es
    /// inválida.
    bool procesarLinea(const std::string& limpia, size_t numLinea,
                       EstadoCarga& est, std::string& error);

    /// @brief Procesa una línea en formato .graf; false (y error) si es
    /// inválida.
    bool procesarGrafinador(const std::string& limpia, size_t numLinea,
                            EstadoCarga& est, std::string& error);

    /// @brief Procesa una línea DIMACS; false (y error) si es inválida.
    bool procesarDimacs(const std::string& limpia, size_t numLinea,
                        std::string& error);

    /// @brief Procesa una línea de lista de aristas; false (y error) si es
    /// inválida.
    bool procesarListaAristas(const std::string& linea, size_t numLinea,
                              std::string& error);

    /// @brief Comprueba la coherencia final de un .graf; false (y error) si
    /// falla.
    bool validarGrafinador(const EstadoCarga& est, std::string& error);

   public:
    /// @brief Crea un dataset vacío.
    DatasetGrafo();

    /// @brief Carga un dataset (.graf, DIMACS o lista de aristas TXT/CSV) solo
    /// en memoria.
    bool cargarDesdeArchivo(const std::string& ruta, std::string& error);

    /// @brief Ejecuta Dijkstra (SSSP) entre los nombres de vértice indicados.
    ResultadoDataset calcularRutaOptima(const std::string& nombreInicio,
                                        const std::string& nombreFin,
                                        bool noDirigido) const;

    /// @brief Indica si hay un dataset cargado.
    bool estaCargado() const;

    /// @brief La ruta del archivo cargado.
    const std::string& obtenerRuta() const;

    /// @brief El formato detectado del archivo cargado.
    const std::string& obtenerFormato() const;

    /// @brief El tiempo que tardó la carga, en milisegundos.
    double obtenerTiempoCargaMs() const;

    /// @brief El número de vértices.
    size_t numVertices() const;

    /// @brief El número de aristas.
    size_t numAristas() const;

    /// @brief Los nombres de los vértices; la posición de cada uno es su
    /// índice.
    const std::vector<std::string>& obtenerNombresVertices() const;

    /// @brief Las aristas del dataset.
    const std::vector<AristaRaw>& obtenerAristas() const;

    /// @brief El vértice de inicio guardado en el archivo, si lo había.
    const std::optional<std::string>& obtenerInicioSugerido() const;

    /// @brief El vértice de fin guardado en el archivo, si lo había.
    const std::optional<std::string>& obtenerFinSugerido() const;
};

}  // namespace inador

#endif
