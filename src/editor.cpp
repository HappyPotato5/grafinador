
#define IMGUI_DEFINE_MATH_OPERATORS

#include <iostream>

#include "imgui.h"
#include "editor.hpp"


using inador::Editor;


// ---------------------------------------------------------------------
// Private
//---------------------------------------------------------------------

Editor *Editor::instancia_ = nullptr;

Editor::Editor() 
    : menuBar(),
      grafo(),
      estiloActual(0),
      estiloNuevo(0),
      pos{0,0},
      zoom(1.0f),
      tamanoFuente(TAMANO_INICIAL_FUENTE),
      colorFondo_(ImColor(141, 167, 190)),
      verticeSeleccionado{},
      aristaSeleccionada{}
{}

void Editor::dibujar_() {
    menuBar.draw();

    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->WorkPos);
    ImGui::SetNextWindowSize(ImGui::GetMainViewport()->WorkSize);

    ImGui::PushStyleColor(ImGuiCol_WindowBg, {0,0,0,0});

    ImGui::Begin("WorkspaceWindow", nullptr, 
        ImGuiWindowFlags_NoResize 
        | ImGuiWindowFlags_NoCollapse 
        | ImGuiWindowFlags_NoTitleBar 
        | ImGuiWindowFlags_NoBringToFrontOnFocus
    );
    
    grafo.dibujar();

    auto workspaceSize = ImGui::GetContentRegionAvail();

    ImGui::InvisibleButton("Workspace", workspaceSize);

    ImVec2 pos = ImGui::GetMousePos();

    if (ImGui::IsItemClicked()) {
        verticeSeleccionado = grafo.seleccionarVertice(pos);

        if (!verticeSeleccionado) {
            aristaSeleccionada = grafo.seleccionarArista(pos);
        }
    }

    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        grafo.addVertex(realAVirtual_(pos));
    }

    if (ImGui::IsKeyPressed(ImGuiKey_Delete)) {
        std::cout << "Pressed delete!" << std::endl;
    }

    ImGui::End();

    ImGui::PopStyleColor();
}

void Editor::actualizarEstilo_() {
    if (estiloNuevo != estiloActual) {
        estiloActual = estiloNuevo;

        switch (estiloActual) {
            case 0: ImGui::StyleColorsClassic(); break;
            case 1: ImGui::StyleColorsDark(); break;
            case 2: ImGui::StyleColorsLight(); break;
        }

        colorFondo_ = COLORES[estiloActual];
    }
    ImGui::GetIO().FontGlobalScale = tamanoFuente/TAMANO_ORIGINAL_FUENTE;
}

ImColor Editor::getColorFondo_() {
    return colorFondo_;
}

ImColor Editor::colorComplementario_() {
    ImU32 color = COLORES[estiloActual];

    uint8_t r = (color >> IM_COL32_R_SHIFT) & 0xFF;
    uint8_t g = (color >> IM_COL32_G_SHIFT) & 0xFF;
    uint8_t b = (color >> IM_COL32_B_SHIFT) & 0xFF;
    uint8_t a = (color >> IM_COL32_A_SHIFT) & 0xFF;

    return ImColor(255 - r, 255 - g, 255 - b, a);
}

ImVec2 Editor::virtualAReal_(ImVec2 virtual_) {
    return virtual_ * zoom + centro() + pos;
}

ImVec2 Editor::realAVirtual_(ImVec2 real) {
    return (real - centro() - pos) / zoom;
}

float Editor::virtualAReal_(float virtual_) {
    return virtual_ * zoom;
}

float Editor::realAVirtual_(float real) {
    return real / zoom;
}

ImVec2 Editor::escalarConFuente_(ImVec2 tamano) {
    return tamano * instancia()->tamanoFuente / TAMANO_INICIAL_FUENTE;
}

// ---------------------------------------------------------------------
// Public
//---------------------------------------------------------------------

Editor *Editor::instancia() {
    if (Editor::instancia_ == nullptr) {
        Editor::instancia_ = new Editor();
    }
    return Editor::instancia_;
}

void Editor::dibujar() { instancia()->dibujar_(); }
void Editor::actualizarEstilo() { instancia()->actualizarEstilo_(); }

ImColor Editor::getColorFondo() { return instancia()->getColorFondo_(); }
ImColor Editor::colorComplementario()  { return instancia()->colorComplementario_(); }

ImVec2 Editor::centro() {
    return ImGui::GetContentRegionMax() / 2.0f;
}

ImVec2 Editor::virtualAReal(ImVec2 virtual_) { return instancia()->virtualAReal_(virtual_); }
ImVec2 Editor::realAVirtual(ImVec2 real) { return instancia()->realAVirtual_(real); }

float Editor::virtualAReal(float virtual_) { return instancia()->virtualAReal_(virtual_); }
float Editor::realAVirtual(float real) { return instancia()->realAVirtual_(real); }

ImVec2 Editor::escalarConFuente(ImVec2 tamano) { return instancia()->escalarConFuente_(tamano); }