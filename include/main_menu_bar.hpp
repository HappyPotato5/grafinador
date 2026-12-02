#ifndef MAIN_MENU_BAR_HPP
#define MAIN_MENU_BAR_HPP

namespace inador {

class MainMenuBar {
    bool enTutorial;
    bool enSelectorTema;
    bool enSelectorFuente;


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
    void tablaIncidencia();

    /// @brief Traza la ruta optima entre inicio y fin.
    ///
    /// POR HACER
    void rutaOptima();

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

  public:
    /// @brief Crea una nueva barra de menus.
    MainMenuBar();

    /// @brief Dibuja la barra de menus.
    void draw();
};

}

#endif