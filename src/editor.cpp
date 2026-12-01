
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
      temaColorActual((TemaColor)0),
      temaGuiActual((TemaGui)0),
      temaColorNuevo(0),
      temaGuiNuevo(0),
      pos{0,0},
      zoom(1.0f),
      tamanoFuente(TAMANO_INICIAL_FUENTE),
      posRaton{0,0}
{}

void Editor::dibujar_() {
    menuBar.draw();

    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->WorkPos);
    ImGui::SetNextWindowSize(ImGui::GetMainViewport()->WorkSize);

    ImGui::Begin("WorkspaceWindow", nullptr, 
        ImGuiWindowFlags_NoResize 
        | ImGuiWindowFlags_NoCollapse 
        | ImGuiWindowFlags_NoTitleBar 
        | ImGuiWindowFlags_NoBringToFrontOnFocus
        | ImGuiWindowFlags_NoBackground
    );
    
    grafo.dibujar();

    auto workspaceSize = ImGui::GetContentRegionAvail();

    ImGui::InvisibleButton("Workspace", workspaceSize);

    ImVec2 pos = realAVirtual_(ImGui::GetMousePos());

    if (pos != posRaton) {
        grafo.hover(pos);
    }
    posRaton = pos;

    if (ImGui::IsItemClicked()) {
        grafo.seleccionar(pos);
    }

    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        grafo.addVertex(pos);
    }

    if (ImGui::IsKeyPressed(ImGuiKey_Delete)) {
        std::cout << "Pressed delete!" << std::endl;
    }

    ImGui::End();
}

void Editor::actualizarEstilo_() {
    if (temaGuiNuevo != (int)temaGuiActual) {
        temaGuiActual = (TemaGui)temaGuiNuevo;

        switch (temaGuiActual) {
            case TemaGui::Clasico: ImGui::StyleColorsClassic(); break;
            case TemaGui::Oscuro: ImGui::StyleColorsDark(); break;
            case TemaGui::Claro: ImGui::StyleColorsLight(); break;
        }

    }
    ImGui::GetIO().FontGlobalScale = tamanoFuente/TAMANO_ORIGINAL_FUENTE;
    temaColorActual = (TemaColor)temaColorNuevo;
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

float inador::Editor::escalarConFuente_(float tamano) {
    return tamano * instancia()->tamanoFuente / TAMANO_INICIAL_FUENTE;
}

const inador::PaletaColores &inador::Editor::paleta_() const {
    return PaletaColores::tema(temaColorActual);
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

const inador::PaletaColores &Editor::tema() { return instancia()->paleta_(); }

ImVec2 Editor::centro() {
    return ImGui::GetContentRegionMax() / 2.0f;
}

ImVec2 Editor::virtualAReal(ImVec2 virtual_) { return instancia()->virtualAReal_(virtual_); }
ImVec2 Editor::realAVirtual(ImVec2 real) { return instancia()->realAVirtual_(real); }

float Editor::virtualAReal(float virtual_) { return instancia()->virtualAReal_(virtual_); }
float Editor::realAVirtual(float real) { return instancia()->realAVirtual_(real); }

ImVec2 Editor::escalarConFuente(ImVec2 tamano) { return instancia()->escalarConFuente_(tamano); }

float inador::Editor::escalarConFuente(float tamano) { return instancia()->escalarConFuente_(tamano); }
