#ifndef MAIN_MENU_BAR_HPP
#define MAIN_MENU_BAR_HPP

#include <filesystem>
#include <string>
#include <utility>
#include <vector>

#include "constantes.hpp"
#include "dataset_grafo.hpp"
#include "grafo.hpp"

namespace inador {

/// @brief La clase que gestiona la barra de menus y las ventanas o pop-ups que
/// abre.
class MainMenuBar {
    /// @brief Para qué se abre el diálogo de archivos.
    enum class ModoDialogoArchivo {
        AbrirGrafo,    ///< Abrir un grafo.
        GuardarGrafo,  ///< Guardar el grafo.
        AbrirDataset,  ///< Abrir un dataset.
    };

    /// @brief Si la ventana del tutorial está abierta.
    bool enTutorial{false};

    /// @brief Si la ventana del tema de colores está abierta.
    bool enSelectorTema{false};

    /// @brief Si la ventana del tamaño de fuente está abierta.
    bool enSelectorFuente{false};

    /// @brief Si la ventana de la tabla de incidencia está abierta.
    bool enTablaIncidencia{false};

    /// @brief Si la ventana de la ruta óptima está abierta.
    bool enRutaOptima{false};

    /// @brief Si hay que expandir la ventana de la ruta óptima al dibujarla.
    bool solicitarExpandirRuta{false};

    /// @brief Si la ventana de análisis de datasets está abierta.
    bool enVentanaDataset{false};

    /// @brief Si hay que expandir la ventana de datasets al dibujarla.
    bool solicitarExpandirDataset{false};

    /// @brief Si el diálogo de archivos está abierto.
    bool enDialogoArchivo{false};

    /// @brief Para qué está abierto el diálogo de archivos.
    ModoDialogoArchivo modoDialogoArchivo{ModoDialogoArchivo::AbrirGrafo};

    /// @brief Si hay que abrir el popup del diálogo de archivos en el próximo
    /// fotograma.
    bool solicitarPopupArchivo{false};

    /// @brief Si el diálogo de archivos solo lista archivos .graf.
    bool soloArchivosGraf{false};

    /// @brief Si el diálogo de archivos muestra los elementos ocultos.
    bool mostrarOcultos{false};

    /// @brief Si se está editando a mano la ruta de la carpeta del diálogo de
    /// archivos.
    bool editandoRuta{false};

    /// @brief Ruta del archivo donde se guardó o del que se abrió el grafo por
    /// última vez.
    std::string rutaActual;

    /// @brief Último error del diálogo de archivos, vacío si no hay.
    std::string errorArchivo;

    /// @brief Texto del campo de nombre de archivo.
    char bufferNombre[TAM_NOMBRE]{};

    /// @brief Texto del campo de ruta de la carpeta.
    char bufferRutaDir[TAM_RUTA]{};

    /// @brief Carpeta en la que se empezó.
    std::filesystem::path carpetaInicial;

    /// @brief Carpeta que muestra el diálogo de archivos.
    std::filesystem::path directorioActual;

    /// @brief Carpetas anteriores, para volver atrás.
    std::vector<std::filesystem::path> historialAtras;

    /// @brief Carpetas a las que se puede avanzar tras volver atrás.
    std::vector<std::filesystem::path> historialAdelante;

    /// @brief Nombres de las carpetas de directorioActual.
    std::vector<std::string> carpetasActuales;

    /// @brief Nombres de los archivos de directorioActual.
    std::vector<std::string> archivosActuales;

    /// @brief Carpeta seleccionada en la lista.
    std::string carpetaSeleccionada;

    /// @brief Accesos rápidos del diálogo: nombre y carpeta.
    std::vector<std::pair<std::string, std::filesystem::path>> accesosRapidos;

    /// @brief El dataset cargado, si lo hay.
    DatasetGrafo dataset;

    /// @brief Último resultado de la ruta óptima en el dataset.
    ResultadoDataset resultadoDataset;

    /// @brief Si el dataset se analiza como no dirigido.
    bool datasetNoDirigido{false};

    /// @brief Texto del campo de vértice de inicio de la ventana de datasets.
    char bufferDatasetInicio[TAM_VERTICE]{};

    /// @brief Texto del campo de vértice de fin de la ventana de datasets.
    char bufferDatasetFin[TAM_VERTICE]{};

    /// POR HACER
    ///
    /// Abre un grafo desde un archivo.
    void abrirArchivo();

    /// POR HACER
    ///
    /// Para guardarlo se podría usar toml++.
    void guardarComo();

    /// POR HACER
    ///
    /// Guarda el archivo en el último archivo donde se guardó.
    void guardar();

    /// POR HACER
    ///
    /// Esto no deberia cargar un grafo, ya que podria ser enorme e implementar
    /// el posicionamiento seria infernal.
    ///
    /// En vez de eso deberia mostrar la ruta mas rapida directamente.
    void abrirDataSet();

    /// POR HACER
    ///
    /// La tabla de incidencia deberia ser una ventana.
    ///
    /// Cuando se implemente, cambiar a ventanaTablaIncidencia.
    void ventanaTablaIncidencia();

    /// @brief Traza la ruta optima entre inicio y fin.
    ///
    /// POR HACER
    void rutaOptima();

    /// @brief Gestiona la ventana redimensionable y minimizable que muestra la
    /// ruta óptima.
    void ventanaRutaOptima();

    /// @brief Establece el nodo seleccionado como inicio.
    void inicio();

    /// @brief Establece el nodo seleccionado como fin.
    void fin();

    /// @brief Gestiona la ventana del tema.
    void ventanaTema();

    /// @brief Gestiona la ventana del tamaño de fuente.
    void ventanaTamanoFuente();

    /// @brief Gestiona la ventana del tutorial.
    void ventanaTutorial();

    /// @brief Recopila accesos rápidos del sistema (proyecto, home, raíz y
    /// discos montados).
    void actualizarAccesosRapidos();

    /// @brief Lee y ordena las carpetas y archivos contenidos en
    /// directorioActual.
    void actualizarDirectorio();

    /// @brief Cambia directorioActual al destino indicado y actualiza el
    /// historial de navegación.
    /// @param nuevoDir Carpeta a la que navegar.
    /// @param registrarHistorial Si es true, guarda la carpeta previa en
    /// historialAtras.
    void navegarADirectorio(const std::filesystem::path& nuevoDir,
                            bool registrarHistorial = true);

    /// @brief Gestiona la ventana modal para abrir o guardar un archivo de
    /// grafo.
    void ventanaArchivo();

    /// @brief Botones de navegación y filtros del diálogo de archivo.
    void barraNavegacionArchivo(std::filesystem::path& siguienteDir);

    /// @brief Ruta del diálogo: campo manual o breadcrumbs clicables.
    void rutaInteractivaArchivo(std::filesystem::path& siguienteDir);

    /// @brief Panel izquierdo con los accesos rápidos.
    void panelLugares(std::filesystem::path& siguienteDir, float altoLista);

    /// @brief Panel derecho con carpetas y archivos del directorio actual.
    void panelListaArchivos(std::filesystem::path& siguienteDir, bool esGuardar,
                            bool& ejecutarAccion, float altoLista);

    /// @brief Lista de carpetas (incluida "..") del panel derecho.
    void listarCarpetas(std::filesystem::path& siguienteDir);

    /// @brief Lista de archivos del panel derecho.
    void listarArchivos(bool esGuardar, bool& ejecutarAccion);

    /// @brief Zona inferior: nombre, error y botones del diálogo.
    void zonaInferiorArchivo(const char* textoBoton,
                             std::filesystem::path& siguienteDir,
                             bool& ejecutarAccion);

    /// @brief Guarda o abre el archivo con el nombre escrito en el diálogo.
    void ejecutarAccionArchivo(bool esGuardar, bool esDataset);

    /// @brief Guarda/abre rutaDestino según el modo; true si tuvo éxito.
    bool procesarRutaArchivo(const std::filesystem::path& rutaDestino,
                             bool esGuardar, bool esDataset);

    /// @brief Rellena los vértices por defecto y abre la ventana de dataset.
    void abrirDatasetCargado();

    /// @brief Gestiona la ventana redimensionable y minimizable de análisis de
    /// datasets.
    void ventanaDataset();

    /// @brief Menú "Fichero" de la barra principal.
    void menuFichero();

    /// @brief Menú "Herramientas" de la barra principal.
    void menuHerramientas();

    /// @brief Menú "Ventana"; marca qué popups hay que abrir.
    void menuVentana(bool& abrirPopupTema, bool& abrirPopupFuente);

    /// @brief Menú "Ayuda" de la barra principal.
    void menuAyuda();

    /// @brief Campos de inicio/fin, opciones y recálculo del dataset.
    void controlesDataset();

    /// @brief Resultado (error, sin ruta o camino) del dataset.
    void mostrarResultadoDataset() const;

   public:
    /// @brief Crea una nueva barra de menus.
    MainMenuBar();

    /// @brief Dibuja la barra de menus.
    void draw();
};

}  // namespace inador

#endif