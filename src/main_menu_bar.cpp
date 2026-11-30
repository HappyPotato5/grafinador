#include <string>
#include <stdexcept>
#include <iostream>

#include "imgui.h"
#include "main_menu_bar.hpp"
#include "editor.hpp"

using std::string;
using inador::MainMenuBar;


void noImpl(string what) {
    string mensaje = "¡" + what + " no está implementado aún! ";

    std::cerr << mensaje << std::endl;

    throw std::runtime_error(mensaje);
}

void tooltip(string mensaje) {
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(mensaje.c_str());
    }
}


void MainMenuBar::abrirArchivo() {
    noImpl("Abrir archivo");
}

void MainMenuBar::guardarComo() {
    noImpl("Guardar como");

}

void MainMenuBar::guardar() {
    noImpl("Guardar");
}

void MainMenuBar::abrirDataSet() {
    noImpl("Abrir dataset");
}

void MainMenuBar::tablaIncidencia() {
    noImpl("Tabla incidencia");
}

void MainMenuBar::rutaOptima() {
    noImpl("Ruta óptima");
}

void MainMenuBar::inicio() {
    noImpl("Inicio");
}

void MainMenuBar::fin() {
    noImpl("Fin");
}

void MainMenuBar::ventanaEstilo() {
    if (ImGui::BeginPopupModal("Selector de estilo", &enSelectorEstilo, ImGuiWindowFlags_NoResize)) {
        ImGui::SetWindowSize(Editor::escalarConFuente({300, 150}));

        ImGui::Text("Estilo: "),
        ImGui::SameLine();

        int *estiloActual = &Editor::instancia()->estiloNuevo;
        ImGui::Combo("##Estilo:", estiloActual, ESTILOS, 3);

        Editor::actualizarEstilo();

        if (!enSelectorEstilo) {
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

void MainMenuBar::ventanaTamanoFuente() {
    if (ImGui::BeginPopupModal("Tamaño de fuente", &enSelectorFuente, ImGuiWindowFlags_NoResize)) {
        ImGui::SetWindowSize(Editor::escalarConFuente({300, 150}));

        ImGui::Text("Tamaño: ");
        ImGui::SameLine();

        ImGui::InputFloat("##Tamaño IN", &Editor::instancia()->tamanoFuente);
        Editor::actualizarEstilo();

        if (!enSelectorFuente) {
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

void MainMenuBar::ventanaTutorial() {
    if (enTutorial) {
        ImGui::Begin("Tutorial", &enTutorial);

        ImGui::Text("Crea vértices con doble click.\n");
        ImGui::Text("Selecciónalos con click izquierdo.\n");
        ImGui::Text("Elimínalos seleccionándolos y pulsando la tecla delete.\n");
        ImGui::Text("Únelos arrastrando con click derecho de uno a otro.\n");
        ImGui::Text("Cambia las ponderaciones con doble click sobre la ponderación\n");

        ImGui::End();
    }
}



MainMenuBar::MainMenuBar() 
    : enTutorial(false),
      enSelectorEstilo(false),
      enSelectorFuente(false)
{}

void MainMenuBar::draw() {
    bool abrirPopupEstilo = false;
    bool abrirPopupFuente = false;

    if (ImGui::BeginMainMenuBar()) {
        if(ImGui::BeginMenu("Fichero")) {
            if (ImGui::MenuItem("Abrir archivo")) { abrirArchivo(); }
            tooltip("Abre un grafo desde un archivo.");

            if (ImGui::MenuItem("Guardar Como")) { guardarComo(); }
            tooltip("Guarda el grafo en el fichero especificado.");

            if (ImGui::MenuItem("Guardar")) { guardar(); }
            tooltip("Guarda el grafo en el ultimo archivo donde se guardo.");

            if (ImGui::MenuItem("Abrir dataset")) { abrirDataSet(); }
            tooltip("Abre un dataset para procesarlo");

            ImGui::EndMenu();
        } 

        if(ImGui::BeginMenu("Herramientas")) {
            if (ImGui::MenuItem("Tabla de incidencia")) { tablaIncidencia(); }
            tooltip("Abre una ventana con la tabla de incidencia del grafo");

            // Desactivar cuando no hay inicio o fin
            if (ImGui::MenuItem("Ruta óptima")) { rutaOptima(); }
            tooltip("Muestra la ruta óptima desde el vértice inicio al vértice fin");

            // Desactivar cuando no hay nodo seleccionado
            if (ImGui::MenuItem("Inicio")) { inicio(); }
            tooltip("Establece un vértice como el inicio de la ruta");

            // Desactivar cuando no hay nodo seleccionado
            if (ImGui::MenuItem("Fin")) { fin(); }
            tooltip("Establece un vértice como el fin de la ruta");

            ImGui::EndMenu();
        } 

        if(ImGui::BeginMenu("Ventana")) {
            if (ImGui::MenuItem("Estilo")) { abrirPopupEstilo = true; }
            tooltip("Permite elegir si usar modo oscuro o modo claro");

            if (ImGui::MenuItem("Tamaño fuente")) { abrirPopupFuente = true; }
            tooltip("Permite hacer la letra más grande o pequeña");
            
            ImGui::EndMenu();
        } 

        if(ImGui::BeginMenu("Ayuda")) {
            if (ImGui::MenuItem("Tutorial")) { enTutorial = true; }
            tooltip("Muestra el tutorial de nuevo");

            ImGui::EndMenu();
        }  

        ImGui::EndMainMenuBar();
    }

    if (abrirPopupEstilo) {
        ImGui::OpenPopup("Selector de estilo");
        enSelectorEstilo = true;
    }

    if (abrirPopupFuente) {
        ImGui::OpenPopup("Tamaño de fuente");
        enSelectorFuente = true;
    }

    // Ventanas secundarias
    ventanaTutorial();
    ventanaEstilo();
    ventanaTamanoFuente();
}
