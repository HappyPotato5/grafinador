#include <iostream>

#include "imgui.h"

#include "editor.hpp"

using inador::Editor;


Editor *Editor::instancia_ = nullptr;

Editor::Editor() : menuBar(), colorFondo(ImColor(141, 167, 190)) {}

Editor *Editor::instancia() {
    if (Editor::instancia_ == nullptr) {
        Editor::instancia_ = new Editor();
    }
    return Editor::instancia_;
}

void Editor::dibujar() {
    menuBar.draw();
}
