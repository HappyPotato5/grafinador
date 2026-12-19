
#define IMGUI_DEFINE_MATH_OPERATORS

#include <iostream>
#include <algorithm>

#include "imgui.h"
#include "editor.hpp"


using inador::Editor;


namespace {
    /// @brief La velocidad de zoom.
    constexpr float ZOOM_SPEED = 0.1f;

    /// @brief El zoom mínimo.
    constexpr float ZOOM_MIN = 0.1f;

    /// @brief El zoom máximo.
    constexpr float ZOOM_MAX = 5.0f;

    /// @brief El tiempo mínimo, en segundos, que se debe mantener el click para mover un vértice, o la cámara.
    constexpr float TIEMPO_MIN_MOVER = 0.05f;
}


// ---------------------------------------------------------------------
// Private
//---------------------------------------------------------------------

Editor *Editor::instancia_ = nullptr;

Editor::Editor() 
    : menuBar(),
      grafo(),
      temaColorActual(TEMA_COLOR_POR_DEFECTO),
      
      temaGuiActual((TemaGui)0), // NO CAMBIAR ESTA LINEA

      tiempoClick(0.0f),
      verticeSeleccionado(false),
      temaColorNuevo((int)TEMA_COLOR_POR_DEFECTO),
      temaGuiNuevo(0),
      pos{0,0},
      zoom(1.0f),
      tamanoFuente(TAMANO_INICIAL_FUENTE),
      posVirtRaton{0,0}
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

    const bool enLienzo = ImGui::IsWindowHovered();
    ImVec2 nuevaPos = realAVirtual_(ImGui::GetMousePos());

    if (enLienzo && nuevaPos != posVirtRaton) {
        grafo.hover(nuevaPos);
        posVirtRaton = nuevaPos;
    }

    const float mouseWheel = ImGui::GetIO().MouseWheel;
    if (enLienzo && mouseWheel != 0.0f) {
        float change;

        if (mouseWheel > 0.0f) {
            change = 1.0f + ZOOM_SPEED;
        } else {
            change = 1.0f - ZOOM_SPEED;
        }
        zoom *= change;
        zoom = std::clamp(zoom, ZOOM_MIN, ZOOM_MAX);
    }
    
    grafo.dibujar();

    auto workspaceSize = ImGui::GetContentRegionAvail();

    ImGui::InvisibleButton("Workspace", workspaceSize);

    if (ImGui::IsItemClicked()) {
        verticeSeleccionado = grafo.seleccionar(posVirtRaton);
        tiempoClick = 0.0f;

    } else if (ImGui::IsItemActive()) {
        tiempoClick += ImGui::GetIO().DeltaTime;

        if (tiempoClick > TIEMPO_MIN_MOVER) {
            if (verticeSeleccionado) {
                grafo.mover(ImGui::GetIO().MouseDelta / zoom);

            } else {
                pos += ImGui::GetIO().MouseDelta;
            }
        }
    }

    if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
        if (!grafo.iniciarEdicionPeso(posVirtRaton)) {
            grafo.addVertex(posVirtRaton);
        }
    }

    if (!ImGui::GetIO().WantTextInput
        && (ImGui::IsKeyPressed(ImGuiKey_Backspace, false) || ImGui::IsKeyPressed(ImGuiKey_Delete, false))) {
        grafo.eliminar();
    }

    if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
        grafo.iniciarArista();
    }

    if (ImGui::IsMouseReleased(ImGuiMouseButton_Right)) {
        grafo.acabarArista();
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

inador::Grafo &Editor::obtenerGrafo() { return instancia()->grafo; }
