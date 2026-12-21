// ----------------------------------------------------------------------------------------------------
// DatasetGrafo
// ----------------------------------------------------------------------------------------------------

#include "dataset_grafo.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <functional>
#include <iomanip>
#include <limits>
#include <locale>
#include <queue>
#include <sstream>

#include "constantes.hpp"

using namespace inador;
using inador::DatasetGrafo;
using std::string;

// ----------------------------------------------------------------------------------------------------
// Ayudas de parseo y tokenización
// ----------------------------------------------------------------------------------------------------

/// @brief Recorta los espacios en blanco extremos del texto.
/// @param texto Texto que puede contener espacios, tabs, nuevos
/// @returns Texto sin espacios en blanco en los extremos, o "" si está vacío
std::string recortarTexto(const string& texto) {
    const size_t inicio = texto.find_first_not_of(" \t\r\n");
    if (inicio == string::npos) {
        return "";
    }
    const size_t fin = texto.find_last_not_of(" \t\r\n");
    return texto.substr(inicio, fin - inicio + 1);
}

/// @brief Parsea un token como float exacto.
/// El valor debe estar completo sin caracteres adicionales.
/// @param token String a convertir
/// @param valor Referencia al float que se rellenará
/// @returns true si el parseo fue exitoso y el valor es finito
bool parsearFloatExacto(const string& token, float& valor) {
    std::istringstream ss(token);
    ss.imbue(std::locale::classic());
    return (ss >> valor) && ss.eof() && std::isfinite(valor);
}

/// @brief Parsea un token como entero no negativo.
/// Verifica que solo contenga dígitos antes de parsear.
/// @param token String a convertir
/// @param valor Referencia al tamaño entero que se rellenará
/// @returns true si el parseo fue exitoso y el string contiene solo dígitos
bool parsearEnteroNoNegativo(const string& token, size_t& valor) {
    if (token.empty()) {
        return false;
    }
    for (char c : token) {
        if (c < '0' || c > '9') {
            return false;
        }
    }
    std::istringstream ss(token);
    ss.imbue(std::locale::classic());
    return (ss >> valor) && ss.eof();
}

/// @brief Devuelve true si la línea es un comentario genérico.
/// Detecta líneas vacías o que empiezan con #, %, //, o /*
/// @param lineaLimpia Línea sin espacios en blanco extremos
/// @returns true si es una línea de comentario
bool esLineaComentarioGenerico(const string& lineaLimpia) {
    return lineaLimpia.empty() || lineaLimpia[0] == '#' ||
           lineaLimpia[0] == '%' ||
           (lineaLimpia.size() >= 2 && lineaLimpia[0] == '/' &&
            lineaLimpia[1] == '/');
}

/// @brief Tokeniza una línea convirtiendo comas y semicolones a espacios.
/// @param linea Línea de texto que se tokenizeará
/// @returns Vector con los tokens divididos
std::vector<string> tokenizarLineaDataset(string linea) {
    for (char& c : linea) {
        if (c == ',' || c == ';') {
            c = ' ';
        }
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

// ----------------------------------------------------------------------------------------------------
// Métodos de DatasetGrafo
// ----------------------------------------------------------------------------------------------------

DatasetGrafo::DatasetGrafo() = default;

/// @brief Devuelve el índice del vértice con ese nombre, creándolo si no
/// existe.
size_t DatasetGrafo::obtenerOCrearVertice(const string& nombre) {
    auto it = indicePorNombre.find(nombre);
    if (it != indicePorNombre.end()) {
        return it->second;
    }
    const size_t idx = nombresVertices.size();
    nombresVertices.push_back(nombre);
    indicePorNombre.emplace(nombre, idx);
    return idx;
}

/// @brief Devuelve true si hay un dataset cargado en memoria.
bool DatasetGrafo::estaCargado() const { return cargado; }

/// @brief Devuelve la ruta del archivo cargado.
const string& DatasetGrafo::obtenerRuta() const { return rutaArchivo; }

/// @brief Devuelve el formato detectado del archivo cargado.
const string& DatasetGrafo::obtenerFormato() const { return formatoDetectado; }

/// @brief Devuelve el tiempo de carga en milisegundos.
double DatasetGrafo::obtenerTiempoCargaMs() const { return tiempoCargaMs; }

/// @brief Devuelve el número de vértices en el dataset.
size_t DatasetGrafo::numVertices() const { return nombresVertices.size(); }

/// @brief Devuelve el número de aristas en el dataset.
size_t DatasetGrafo::numAristas() const { return aristas.size(); }

/// @brief Devuelve los nombres de los vértices.
const std::vector<string>& DatasetGrafo::obtenerNombresVertices() const {
    return nombresVertices;
}

/// @brief Devuelve las aristas del dataset (índices y pesos).
const std::vector<DatasetGrafo::AristaRaw>& DatasetGrafo::obtenerAristas()
    const {
    return aristas;
}

/// @brief Devuelve el vértice de inicio sugerido si está disponible.
const std::optional<string>& DatasetGrafo::obtenerInicioSugerido() const {
    return inicioSugerido;
}

/// @brief Devuelve el vértice de fin sugerido si está disponible.
const std::optional<string>& DatasetGrafo::obtenerFinSugerido() const {
    return finSugerido;
}

// ----------------------------------------------------------------------------------------------------
// Implementación: cargarDesdeArchivo
// ----------------------------------------------------------------------------------------------------

namespace {
/// @brief Guarda en error el mensaje con el número de línea y devuelve false.
bool errorLinea(string& error, const string& msg, size_t numLinea) {
    error = msg + " en la línea " + std::to_string(numLinea) + ".";
    return false;
}

/// @brief Crea un flujo de lectura sobre texto con locale clásico.
std::istringstream abrirFlujo(const string& texto) {
    std::istringstream flujo(texto);
    flujo.imbue(std::locale::classic());
    return flujo;
}
}  // namespace

bool DatasetGrafo::procesarListaAristas(const string& linea, size_t numLinea,
                                        string& error) {
    const auto tokens = tokenizarLineaDataset(linea);
    if (tokens.empty()) {
        return true;
    }
    if (tokens.size() < 2) {
        return errorLinea(error, "Línea de arista incompleta", numLinea);
    }
    float peso = PESO_DEFECTO;
    if ((tokens.size() >= 3) && (!parsearFloatExacto(tokens[2], peso))) {
        return errorLinea(error, "Peso inválido", numLinea);
    }
    const size_t origen  = obtenerOCrearVertice(tokens[0]);
    const size_t destino = obtenerOCrearVertice(tokens[1]);
    aristas.push_back({.origen = origen, .destino = destino, .peso = peso});
    return true;
}

bool DatasetGrafo::procesarGrafinador(const string& limpia, size_t numLinea,
                                      EstadoCarga& est, string& error) {
    auto flujo = abrirFlujo(limpia);
    string tipo;
    flujo >> tipo;

    if (tipo == "V") {
        float posX = 0.0F;
        float posY = 0.0F;
        string nombre;
        if (!(flujo >> posX >> posY >> std::quoted(nombre))) {
            return errorLinea(error, "Vértice mal formado", numLinea);
        }
        indicePorNombre.emplace(nombre, nombresVertices.size());
        nombresVertices.push_back(nombre);
    } else if (tipo == "A") {
        size_t origen  = 0;
        size_t destino = 0;
        float peso     = PESO_DEFECTO;
        if (!(flujo >> origen >> destino >> peso)) {
            return errorLinea(error, "Arista mal formada", numLinea);
        }
        aristas.push_back({.origen = origen, .destino = destino, .peso = peso});
    } else if (tipo == "INICIO" || tipo == "FIN") {
        size_t idx = 0;
        if (flujo >> idx) {
            (tipo == "INICIO" ? est.inicioIdx : est.finIdx) = idx;
        }
    }
    return true;
}

bool DatasetGrafo::procesarDimacs(const string& limpia, size_t numLinea,
                                  string& error) {
    auto flujo = abrirFlujo(limpia);
    string tipo;
    flujo >> tipo;
    if (tipo != "a" && tipo != "e") {
        return true;  // Comentarios y cabecera DIMACS ignorados
    }

    string uStr;
    string vStr;
    string pesoStr;
    if (!(flujo >> uStr >> vStr)) {
        return errorLinea(error, "Arco DIMACS mal formado", numLinea);
    }
    float peso = PESO_DEFECTO;
    if ((flujo >> pesoStr) && !parsearFloatExacto(pesoStr, peso)) {
        return errorLinea(error, "Peso DIMACS inválido", numLinea);
    }
    const size_t origen  = obtenerOCrearVertice(uStr);
    const size_t destino = obtenerOCrearVertice(vStr);
    aristas.push_back({.origen = origen, .destino = destino, .peso = peso});
    return true;
}

/// @brief Detecta el formato con la primera línea significativa. Si la línea
/// queda consumida (cabecera) marca est.saltar.
bool DatasetGrafo::detectarFormato(const string& limpia, size_t numLinea,
                                   EstadoCarga& est, string& error) {
    auto flujo = abrirFlujo(limpia);
    string primero;
    flujo >> primero;
    est.saltar = true;

    if (primero == "GRAFINADOR") {
        int version = 0;
        if (!(flujo >> version) || version != VERSION_GRAF) {
            error = "Versión de archivo .graf no soportada.";
            return false;
        }
        est.formato      = TipoFormato::Grafinador;
        formatoDetectado = "Grafinador (.graf)";
        return true;
    }
    if (primero == "c") {
        est.pendientesC.push_back(limpia);
        return true;
    }
    if (primero == "p") {
        string subtipo;
        size_t numV = 0;
        size_t numA = 0;
        if (flujo >> subtipo >> numV >> numA) {
            est.formato      = TipoFormato::Dimacs;
            formatoDetectado = "DIMACS (" + subtipo + ")";
            nombresVertices.reserve(numV);
            indicePorNombre.reserve(numV);
            aristas.reserve(numA);
            est.pendientesC.clear();
            return true;
        }
    }

    est.saltar = false;
    if ((primero == "a" || primero == "e") && !est.pendientesC.empty()) {
        est.formato      = TipoFormato::Dimacs;
        formatoDetectado = "DIMACS";
    } else {
        est.formato      = TipoFormato::ListaAristas;
        formatoDetectado = "Lista de aristas";
        for (const auto& pend : est.pendientesC) {
            if (!procesarListaAristas(pend, numLinea, error)) {
                return false;
            }
        }
    }
    est.pendientesC.clear();
    return true;
}

bool DatasetGrafo::procesarLinea(const string& limpia, size_t numLinea,
                                 EstadoCarga& est, string& error) {
    if (est.formato == TipoFormato::Grafinador) {
        return procesarGrafinador(limpia, numLinea, est, error);
    }
    if (est.formato == TipoFormato::Dimacs) {
        return procesarDimacs(limpia, numLinea, error);
    }
    return procesarListaAristas(limpia, numLinea, error);
}

bool DatasetGrafo::validarGrafinador(const EstadoCarga& est, string& error) {
    const size_t total = nombresVertices.size();
    for (const auto& arista : aristas) {
        if (arista.origen >= total || arista.destino >= total) {
            error =
                "El archivo .graf contiene índices de vértice fuera de rango.";
            return false;
        }
    }
    if (est.inicioIdx && *est.inicioIdx < total) {
        inicioSugerido = nombresVertices[*est.inicioIdx];
    }
    if (est.finIdx && *est.finIdx < total) {
        finSugerido = nombresVertices[*est.finIdx];
    }
    return true;
}

/// @brief Carga un dataset (.graf, DIMACS o lista de aristas TXT/CSV) solo
/// en memoria. Devuelve true si carga con éxito, false en caso de error.
bool DatasetGrafo::cargarDesdeArchivo(const string& ruta, string& error) {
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
    EstadoCarga est;

    string linea;
    size_t numLinea = 0;
    while (std::getline(archivo, linea)) {
        numLinea++;
        const string limpia = recortarTexto(linea);
        if (esLineaComentarioGenerico(limpia)) {
            continue;
        }
        if (est.formato == TipoFormato::Desconocido) {
            if (!nuevo.detectarFormato(limpia, numLinea, est, error)) {
                return false;
            }
            if (est.saltar) {
                continue;
            }
        }
        if (!nuevo.procesarLinea(limpia, numLinea, est, error)) {
            return false;
        }
    }

    if (est.formato == TipoFormato::Grafinador &&
        !nuevo.validarGrafinador(est, error)) {
        return false;
    }
    if (nuevo.nombresVertices.empty()) {
        error = "No se encontraron vértices ni aristas válidos en el archivo.";
        return false;
    }

    const auto tFin = std::chrono::steady_clock::now();
    nuevo.tiempoCargaMs =
        std::chrono::duration<double, std::milli>(tFin - tInicio).count();
    nuevo.cargado = true;
    *this         = std::move(nuevo);

    error.clear();
    return true;
}

// ----------------------------------------------------------------------------------------------------
// Implementación: calcularRutaOptima
// ----------------------------------------------------------------------------------------------------

namespace {
/// @brief Lista de adyacencia: (destino, peso) por vértice.
using Adyacencia = std::vector<std::vector<std::pair<size_t, float>>>;

/// @brief Resultado de Dijkstra.
struct SalidaDijkstra {
    /// @brief Distancia mínima a cada vértice.
    std::vector<double> dist;

    /// @brief Predecesor de cada vértice.
    std::vector<size_t> prev;

    /// @brief Peso de la arista desde el predecesor.
    std::vector<float> pesoPrev;
};

/// @brief Construye la lista de adyacencia; false si hay pesos negativos.
bool construirAdyacencia(const std::vector<DatasetGrafo::AristaRaw>& aristas,
                         bool noDirigido, Adyacencia& ady) {
    const size_t total = ady.size();
    for (const auto& arista : aristas) {
        if (!std::isfinite(arista.peso) || arista.peso < 0.0F) {
            return false;
        }
        if (arista.origen >= total || arista.destino >= total) {
            continue;
        }
        ady[arista.origen].emplace_back(arista.destino, arista.peso);
        if (noDirigido && arista.origen != arista.destino) {
            ady[arista.destino].emplace_back(arista.origen, arista.peso);
        }
    }
    return true;
}

/// @brief Caminos mínimos desde origen, parando al alcanzar destino.
SalidaDijkstra dijkstra(
    const Adyacencia& ady,
    size_t origen,  // NOLINT(bugprone-easily-swappable-parameters)
    size_t destino) {
    const size_t total = ady.size();
    SalidaDijkstra sal{
        .dist     = std::vector<double>(total, INF),
        .prev     = std::vector<size_t>(total, SIN_PREVIO),
        .pesoPrev = std::vector<float>(total, 0.0F),
    };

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
        for (const auto& [vecino, peso] : ady[nodo]) {
            const double nueva = distU + static_cast<double>(peso);
            if (nueva < sal.dist[vecino]) {
                sal.dist[vecino]     = nueva;
                sal.prev[vecino]     = nodo;
                sal.pesoPrev[vecino] = peso;
                cola.emplace(nueva, vecino);
            }
        }
    }
    return sal;
}

/// @brief Reconstruye el camino origen->destino; false si no hay predecesor.
bool reconstruirCamino(
    const SalidaDijkstra& sal,
    size_t origen,  // NOLINT(bugprone-easily-swappable-parameters)
    size_t destino, std::vector<size_t>& vertices, std::vector<float>& pesos) {
    for (size_t actual = destino; actual != origen; actual = sal.prev[actual]) {
        if (sal.prev[actual] == SIN_PREVIO) {
            return false;
        }
        vertices.push_back(actual);
        pesos.push_back(sal.pesoPrev[actual]);
    }
    vertices.push_back(origen);
    std::ranges::reverse(vertices);
    std::ranges::reverse(pesos);
    return true;
}
}  // namespace

/// @brief Calcula la ruta óptima usando el algoritmo de Dijkstra entre dos
/// vértices. Soporta gráficos dirigidos y no dirigidos.
inador::ResultadoDataset DatasetGrafo::calcularRutaOptima(
    const string& nombreInicio, const string& nombreFin,
    bool noDirigido) const {
    inador::ResultadoDataset res;
    res.calculado    = true;
    res.nombreInicio = recortarTexto(nombreInicio);
    res.nombreFin    = recortarTexto(nombreFin);

    if (!cargado) {
        res.mensajeError = "No hay ningún dataset cargado.";
        return res;
    }
    const auto itInicio = indicePorNombre.find(res.nombreInicio);
    if (itInicio == indicePorNombre.end()) {
        res.mensajeError = "El vértice de inicio '" + res.nombreInicio +
                           "' no existe en el dataset.";
        return res;
    }
    const auto itFin = indicePorNombre.find(res.nombreFin);
    if (itFin == indicePorNombre.end()) {
        res.mensajeError = "El vértice de fin '" + res.nombreFin +
                           "' no existe en el dataset.";
        return res;
    }

    const size_t origen  = itInicio->second;
    const size_t destino = itFin->second;

    // Caso trivial: vértice único
    if (origen == destino) {
        res.encontrada = true;
        res.nombresCamino.push_back(nombresVertices[origen]);
        res.pesoTotal = 0.0;
        return res;
    }

    Adyacencia ady(nombresVertices.size());
    if (!construirAdyacencia(aristas, noDirigido, ady)) {
        res.mensajeError =
            "El dataset contiene aristas con peso negativo; Dijkstra "
            "requiere pesos >= 0.";
        return res;
    }

    const auto tInicio       = std::chrono::steady_clock::now();
    const SalidaDijkstra sal = dijkstra(ady, origen, destino);
    const auto tFin          = std::chrono::steady_clock::now();
    res.tiempoCalculoMs =
        std::chrono::duration<double, std::milli>(tFin - tInicio).count();

    std::vector<size_t> caminoVertices;
    std::vector<float> caminoPesos;
    if (!std::isfinite(sal.dist[destino]) ||
        !reconstruirCamino(sal, origen, destino, caminoVertices, caminoPesos)) {
        return res;
    }

    for (const size_t idx : caminoVertices) {
        res.nombresCamino.push_back(nombresVertices[idx]);
    }
    res.pesosCamino = std::move(caminoPesos);
    res.pesoTotal   = sal.dist[destino];
    res.encontrada  = true;
    return res;
}
