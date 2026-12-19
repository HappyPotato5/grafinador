#ifndef MAIN_MENU_BAR_HPP
#define MAIN_MENU_BAR_HPP

#include <string>
#include <filesystem>
#include <vector>
#include <utility>

#include "grafo.hpp"

namespace inador {

class MainMenuBar {

    enum class ModoDialogoArchivo {
        AbrirGrafo,
        GuardarGrafo,
        AbrirDataset
    };

    bool enTutorial;
    bool enSelectorTema;
    bool enSelectorFuente;
    bool enTablaIncidencia;
    bool enRutaOptima;
    bool solicitarExpandirRuta;
    bool enVentanaDataset;
    bool solicitarExpandirDataset;
    bool enDialogoArchivo;
    ModoDialogoArchivo modoDialogoArchivo;
    bool solicitarPopupArchivo;
    bool soloArchivosGraf;
    bool mostrarOcultos;
    bool editandoRuta;
    std::string rutaActual;
    std::string errorArchivo;
    char bufferNombre[256];
    char bufferRutaDir[512];
    std::filesystem::path carpetaInicial;
    std::filesystem::path directorioActual;
    std::vector<std::filesystem::path> historialAtras;
    std::vector<std::filesystem::path> historialAdelante;
    std::vector<std::string> carpetasActuales;
    std::vector<std::string> archivosActuales;
    std::string carpetaSeleccionada;
    std::vector<std::pair<std::string, std::filesystem::path>> accesosRapidos;
    DatasetGrafo dataset;
    DatasetGrafo::ResultadoDataset resultadoDataset;
    bool datasetNoDirigido;
    char bufferDatasetInicio[128];
    char bufferDatasetFin[128];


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
    /// Esto no deberia cargar un grafo, ya que podria ser enorme e implementar el posicionamiento seria infernal.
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

    /// @brief Gestiona la ventana redimensionable y minimizable que muestra la ruta óptima.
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

    /// @brief Recopila accesos rápidos del sistema (proyecto, home, raíz y discos montados).
    void actualizarAccesosRapidos();

    /// @brief Lee y ordena las carpetas y archivos contenidos en directorioActual.
    void actualizarDirectorio();

    /// @brief Cambia directorioActual al destino indicado y actualiza el historial de navegación.
    /// @param nuevoDir Carpeta a la que navegar.
    /// @param registrarHistorial Si es true, guarda la carpeta previa en historialAtras.
    void navegarADirectorio(const std::filesystem::path &nuevoDir, bool registrarHistorial = true);

    /// @brief Gestiona la ventana modal para abrir o guardar un archivo de grafo.
    void ventanaArchivo();

    /// @brief Gestiona la ventana redimensionable y minimizable de análisis de datasets.
    void ventanaDataset();

  public:
    /// @brief Crea una nueva barra de menus.
    MainMenuBar();

    /// @brief Dibuja la barra de menus.
    void draw();
};

}

#endif