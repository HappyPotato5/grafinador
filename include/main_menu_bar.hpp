#ifndef MAIN_MENU_BAR_HPP
#define MAIN_MENU_BAR_HPP

namespace inador {

class MainMenuBar {
    bool enTutorial;
    bool enSelectorEstilo;
    bool enSelectorFuente;


    void abrirArchivo();

    void guardarComo();

    void guardar();

    void abrirDataSet();

    void tablaIncidencia();

    void rutaOptima();

    void inicio();

    void fin();

    void ventanaEstilo();

    void ventanaTamanoFuente();

    void ventanaTutorial();

  public:
    MainMenuBar();

    void draw();
};

}

#endif