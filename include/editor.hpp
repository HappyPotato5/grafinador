#ifndef EDITOR_HPP
#define EDITOR_HPP

#include "main_menu_bar.hpp"

namespace inador {


class Editor {
    static Editor *instancia_;
    MainMenuBar menuBar;

    Editor();

  public:
    ImColor colorFondo;

    Editor(Editor &other) = delete;
    Editor &operator=(const Editor &other) = delete;

    static Editor *instancia();

    void dibujar();
};


}

#endif