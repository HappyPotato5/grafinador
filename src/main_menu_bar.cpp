#include <string>
#include <stdexcept>
#include <iostream>
#include <cstdio>
#include <algorithm>
#include <filesystem>
#include <cstdlib>
#include <limits>

#include "imgui.h"
#include "main_menu_bar.hpp"
#include "editor.hpp"

using std::string;
using inador::MainMenuBar;
namespace fs = std::filesystem;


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

void MainMenuBar::actualizarAccesosRapidos() {
    accesosRapidos.clear();

    auto anadirSiExiste = [this](const string &etiqueta, const fs::path &ruta) {
        std::error_code ec;
        if (ruta.empty() || !fs::exists(ruta, ec) || !fs::is_directory(ruta, ec)) {
            return;
        }

        const fs::path norm = fs::weakly_canonical(ruta, ec);
        const fs::path destino = ec ? ruta : norm;

        for (const auto &existente : accesosRapidos) {
            if (existente.second == destino) { return; }
        }
        accesosRapidos.push_back({etiqueta, destino});
    };

    std::error_code ec;
    if (carpetaInicial.empty()) {
        carpetaInicial = fs::current_path(ec);
    }

    anadirSiExiste("Proyecto", carpetaInicial);

    const char *homeEnv = std::getenv("HOME");
    if (!homeEnv) { homeEnv = std::getenv("USERPROFILE"); }

    if (homeEnv && homeEnv[0] != '\0') {
        const fs::path home(homeEnv);
        anadirSiExiste("Inicio (~)", home);
        anadirSiExiste("Escritorio", home / "Escritorio");
        anadirSiExiste("Desktop", home / "Desktop");
        anadirSiExiste("Documentos", home / "Documentos");
        anadirSiExiste("Documents", home / "Documents");
        anadirSiExiste("Descargas", home / "Descargas");
        anadirSiExiste("Downloads", home / "Downloads");
    }

    if (!directorioActual.empty() && directorioActual.has_root_path()) {
        anadirSiExiste("Raíz (" + directorioActual.root_path().string() + ")", directorioActual.root_path());
    } else {
        anadirSiExiste("Raíz (/)", fs::path("/"));
    }

    const char *userEnv = std::getenv("USER");
    if (userEnv && userEnv[0] != '\0') {
        const fs::path mediaUser = fs::path("/media") / userEnv;
        if (fs::exists(mediaUser, ec) && fs::is_directory(mediaUser, ec)) {
            fs::directory_iterator it(mediaUser, fs::directory_options::skip_permission_denied, ec);
            for (fs::directory_iterator fin; it != fin && !ec; it.increment(ec)) {
                std::error_code ecSub;
                if (it->is_directory(ecSub)) {
                    anadirSiExiste("[Disco] " + it->path().filename().string(), it->path());
                }
            }
        }
    }

    const fs::path mnt("/mnt");
    if (fs::exists(mnt, ec) && fs::is_directory(mnt, ec)) {
        fs::directory_iterator it(mnt, fs::directory_options::skip_permission_denied, ec);
        for (fs::directory_iterator fin; it != fin && !ec; it.increment(ec)) {
            std::error_code ecSub;
            if (it->is_directory(ecSub)) {
                anadirSiExiste("[Disco] " + it->path().filename().string(), it->path());
            }
        }
    }
}

void MainMenuBar::actualizarDirectorio() {
    carpetasActuales.clear();
    archivosActuales.clear();
    carpetaSeleccionada.clear();

    std::error_code ec;
    if (directorioActual.empty() || !fs::exists(directorioActual, ec)) {
        directorioActual = fs::current_path(ec);
    }

    std::snprintf(bufferRutaDir, sizeof(bufferRutaDir), "%s", directorioActual.string().c_str());

    fs::directory_iterator it(
        directorioActual,
        fs::directory_options::skip_permission_denied,
        ec
    );
    if (ec) {
        errorArchivo = "No se pudo leer la carpeta: " + ec.message();
        return;
    }

    for (fs::directory_iterator fin; it != fin && !ec; it.increment(ec)) {
        const auto &entrada = *it;
        std::error_code ecEntrada;
        const string nombre = entrada.path().filename().string();

        if (!mostrarOcultos && !nombre.empty() && nombre[0] == '.') {
            continue;
        }

        if (entrada.is_directory(ecEntrada)) {
            carpetasActuales.push_back(nombre);
        } else if (entrada.is_regular_file(ecEntrada)) {
            if (!soloArchivosGraf || entrada.path().extension() == ".graf") {
                archivosActuales.push_back(nombre);
            }
        }
    }

    std::sort(carpetasActuales.begin(), carpetasActuales.end());
    std::sort(archivosActuales.begin(), archivosActuales.end());
}

void MainMenuBar::navegarADirectorio(const fs::path &nuevoDir, bool registrarHistorial) {
    std::error_code ec;
    if (nuevoDir.empty() || !fs::exists(nuevoDir, ec) || !fs::is_directory(nuevoDir, ec)) {
        errorArchivo = "La carpeta destino no existe o no es accesible.";
        return;
    }

    const fs::path normalizado = fs::weakly_canonical(nuevoDir, ec);
    const fs::path destino = ec ? nuevoDir : normalizado;

    if (registrarHistorial && !directorioActual.empty() && destino != directorioActual) {
        historialAtras.push_back(directorioActual);
        historialAdelante.clear();
    }

    directorioActual = destino;
    editandoRuta = false;
    errorArchivo.clear();
    actualizarDirectorio();
}

void MainMenuBar::abrirArchivo() {
    modoDialogoArchivo = ModoDialogoArchivo::AbrirGrafo;
    editandoRuta = false;
    errorArchivo.clear();
    historialAtras.clear();
    historialAdelante.clear();

    std::error_code ec;
    if (directorioActual.empty() || !fs::exists(directorioActual, ec)) {
        directorioActual = fs::current_path(ec);
    }

    bufferNombre[0] = '\0';
    actualizarAccesosRapidos();
    actualizarDirectorio();
    solicitarPopupArchivo = true;
}

void MainMenuBar::guardarComo() {
    modoDialogoArchivo = ModoDialogoArchivo::GuardarGrafo;
    editandoRuta = false;
    errorArchivo.clear();
    historialAtras.clear();
    historialAdelante.clear();

    std::error_code ec;
    if (directorioActual.empty() || !fs::exists(directorioActual, ec)) {
        directorioActual = fs::current_path(ec);
    }

    const string nombreInicial = rutaActual.empty()
        ? "grafo.graf"
        : fs::path(rutaActual).filename().string();
    std::snprintf(bufferNombre, sizeof(bufferNombre), "%s", nombreInicial.c_str());

    actualizarAccesosRapidos();
    actualizarDirectorio();
    solicitarPopupArchivo = true;
}

void MainMenuBar::guardar() {
    if (rutaActual.empty()) {
        guardarComo();
        return;
    }

    if (!Editor::obtenerGrafo().guardarEnArchivo(rutaActual, errorArchivo)) {
        const fs::path p(rutaActual);
        std::error_code ec;
        if (p.has_parent_path() && fs::exists(p.parent_path(), ec)) {
            directorioActual = p.parent_path();
        }

        modoDialogoArchivo = ModoDialogoArchivo::GuardarGrafo;
        editandoRuta = false;
        historialAtras.clear();
        historialAdelante.clear();
        std::snprintf(bufferNombre, sizeof(bufferNombre), "%s", p.filename().string().c_str());
        actualizarAccesosRapidos();
        actualizarDirectorio();
        solicitarPopupArchivo = true;
    }
}

void MainMenuBar::abrirDataSet() {
    modoDialogoArchivo = ModoDialogoArchivo::AbrirDataset;
    soloArchivosGraf = false;
    editandoRuta = false;
    errorArchivo.clear();
    historialAtras.clear();
    historialAdelante.clear();

    std::error_code ec;
    if (directorioActual.empty() || !fs::exists(directorioActual, ec)) {
        directorioActual = fs::current_path(ec);
    }

    bufferNombre[0] = '\0';
    actualizarAccesosRapidos();
    actualizarDirectorio();
    solicitarPopupArchivo = true;
}

void MainMenuBar::ventanaTablaIncidencia() {
    if (!enTablaIncidencia) { return; }

    ImGui::SetNextWindowSize(Editor::escalarConFuente({500, 350}), ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Matriz de adyacencia", &enTablaIncidencia)) {
        const auto tabla = Editor::obtenerGrafo().obtenerMatrizAdyacencia();

        if (tabla.nombres.empty()) {
            ImGui::Text("El grafo no tiene vértices.");
        } else {
            const int numColumnas = static_cast<int>(tabla.nombres.size()) + 1;
            const ImGuiTableFlags flags =
                ImGuiTableFlags_Borders |
                ImGuiTableFlags_RowBg |
                ImGuiTableFlags_ScrollX |
                ImGuiTableFlags_ScrollY |
                ImGuiTableFlags_SizingFixedFit;

            if (ImGui::BeginTable("MatrizAdyacencia", numColumnas, flags)) {
                ImGui::TableSetupScrollFreeze(1, 1);
                ImGui::TableSetupColumn("Origen \\ Dest.", ImGuiTableColumnFlags_WidthFixed);

                for (size_t c = 0; c < tabla.nombres.size(); c++) {
                    ImGui::TableSetupColumn(tabla.nombres[c].c_str());
                }

                ImGui::TableHeadersRow();

                for (size_t f = 0; f < tabla.nombres.size(); f++) {
                    ImGui::TableNextRow();

                    ImGui::TableSetColumnIndex(0);
                    ImGui::TextUnformatted(tabla.nombres[f].c_str());

                    for (size_t c = 0; c < tabla.nombres.size(); c++) {
                        ImGui::TableSetColumnIndex(static_cast<int>(c) + 1);

                        const std::optional<float> &peso = tabla.matriz[f][c];
                        if (peso) {
                            ImGui::Text("%g", *peso);
                        } else {
                            ImGui::TextDisabled("-");
                        }
                    }
                }

                ImGui::EndTable();
            }
        }
    }

    ImGui::End();
}

void MainMenuBar::rutaOptima() {
    Editor::obtenerGrafo().rutaMasRapida();
    enRutaOptima = true;
    solicitarExpandirRuta = true;
}

void MainMenuBar::ventanaRutaOptima() {
    if (!enRutaOptima) { return; }

    ImGui::SetNextWindowSize(Editor::escalarConFuente({420, 300}), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(
        Editor::escalarConFuente({240, 140}),
        ImVec2(std::numeric_limits<float>::max(), std::numeric_limits<float>::max())
    );

    if (solicitarExpandirRuta) {
        ImGui::SetNextWindowCollapsed(false, ImGuiCond_Always);
        solicitarExpandirRuta = false;
    }

    if (ImGui::Begin("Ruta óptima (Dijkstra)", &enRutaOptima)) {
        const auto &resultado = Editor::obtenerGrafo().obtenerResultadoRuta();

        ImGui::Text("Inicio: %s", resultado.nombreInicio.empty() ? "-" : resultado.nombreInicio.c_str());
        ImGui::SameLine();
        ImGui::TextDisabled("|");
        ImGui::SameLine();
        ImGui::Text("Fin: %s", resultado.nombreFin.empty() ? "-" : resultado.nombreFin.c_str());

        ImGui::Separator();

        if (!resultado.mensajeError.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.35f, 0.35f, 1.0f));
            ImGui::TextWrapped("%s", resultado.mensajeError.c_str());
            ImGui::PopStyleColor();
        } else if (!resultado.encontrada) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.65f, 0.25f, 1.0f));
            ImGui::TextWrapped(
                "No existe ninguna ruta dirigida desde %s hasta %s.",
                resultado.nombreInicio.c_str(),
                resultado.nombreFin.c_str()
            );
            ImGui::PopStyleColor();
        } else {
            ImGui::Text("Peso total: %g", resultado.pesoTotal);
            ImGui::Text("Tramos: %zu", resultado.pesosCamino.size());

            ImGui::Separator();
            ImGui::TextUnformatted("Camino más corto:");

            string secuencia;
            for (size_t i = 0; i < resultado.nombresCamino.size(); i++) {
                if (i > 0) { secuencia += " -> "; }
                secuencia += resultado.nombresCamino[i];
            }
            ImGui::TextWrapped("%s", secuencia.c_str());

            ImGui::Spacing();

            const ImGuiTableFlags flagsTabla =
                ImGuiTableFlags_Borders |
                ImGuiTableFlags_RowBg |
                ImGuiTableFlags_ScrollY |
                ImGuiTableFlags_SizingStretchProp;

            if (ImGui::BeginTable("DetalleRutaOptima", 3, flagsTabla)) {
                ImGui::TableSetupScrollFreeze(0, 1);
                ImGui::TableSetupColumn("Paso", ImGuiTableColumnFlags_WidthFixed);
                ImGui::TableSetupColumn("Tramo");
                ImGui::TableSetupColumn("Peso", ImGuiTableColumnFlags_WidthFixed);
                ImGui::TableHeadersRow();

                for (size_t i = 0; i < resultado.pesosCamino.size(); i++) {
                    ImGui::TableNextRow();

                    ImGui::TableSetColumnIndex(0);
                    ImGui::Text("%zu", i + 1);

                    ImGui::TableSetColumnIndex(1);
                    ImGui::Text(
                        "%s -> %s",
                        resultado.nombresCamino[i].c_str(),
                        resultado.nombresCamino[i + 1].c_str()
                    );

                    ImGui::TableSetColumnIndex(2);
                    ImGui::Text("%g", resultado.pesosCamino[i]);
                }

                ImGui::EndTable();
            }
        }
    }

    ImGui::End();

    if (!enRutaOptima) {
        Editor::obtenerGrafo().limpiarRutaOptima();
    }
}

void MainMenuBar::inicio() {
    Editor::obtenerGrafo().establecerInicio();
}

void MainMenuBar::fin() {
    Editor::obtenerGrafo().establecerFin();
}

void MainMenuBar::ventanaTema() {
    if (ImGui::BeginPopupModal("Selector de tema", &enSelectorTema, ImGuiWindowFlags_NoResize)) {
        ImGui::SetWindowSize(Editor::escalarConFuente({500, 150}));
        
        int * const temaColor = &Editor::instancia()->temaColorNuevo;
        int * const temaGui = &Editor::instancia()->temaGuiNuevo;

        const float tamanoTexto = Editor::escalarConFuente(250);
        const float tamanoCombo = Editor::escalarConFuente(200);

        ImGui::Text("Tema de color:");
        ImGui::SameLine(tamanoTexto);

        ImGui::SetNextItemWidth(tamanoCombo);
        ImGui::Combo("##TemaColor", temaColor, NOMBRES_TEMAS_COLOR, 12);


        ImGui::Text("Tema de interfaz:");
        ImGui::SameLine(tamanoTexto);

        ImGui::SetNextItemWidth(tamanoCombo);
        ImGui::Combo("##TemaInterfaz", temaGui, NOMBRES_TEMAS_GUI, 3);

        Editor::actualizarEstilo();

        if (!enSelectorTema) {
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

        ImGui::SetNextItemWidth(Editor::escalarConFuente(100));
        ImGui::InputFloat("##Tamaño IN", &Editor::instancia()->tamanoFuente, 0, 0, "%g");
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
        
        ImGui::Text("Crea vértices con doble click izquierdo en el lienzo.\n");
        ImGui::Text("Selecciona vértices o aristas con click izquierdo.\n");
        ImGui::Text("Arrastra con click izquierdo para mover un vértice o el lienzo.\n");
        ImGui::Text("Haz zoom con la rueda del ratón.\n");
        ImGui::Text("Elimínalos seleccionándolos y pulsando delete o backspace.\n");
        ImGui::Text("Únelos arrastrando con click derecho de uno a otro.\n");
        ImGui::Text("Cambia las ponderaciones (>= 0) con doble click sobre el peso.\n");
        ImGui::Text("Marca o desmarca el inicio y fin desde Herramientas -> Inicio / Fin.\n");
        ImGui::Text("Consulta la matriz de adyacencia ponderada en Herramientas -> Tabla de incidencia.\n");
        ImGui::Text("Abre y guarda grafos (.graf) desde Fichero -> Abrir archivo, Guardar Como y Guardar.\n");
        ImGui::Text("Cambia colores, interfaz y escala desde Ventana -> Tema y Tamaño fuente.\n");
        ImGui::Text("Analiza grafos grandes sin dibujarlos desde Fichero -> Abrir dataset.\n");
        ImGui::Text("Calcula y resalta el camino más corto (Dijkstra) en Herramientas -> Ruta óptima.\n");

        ImGui::End();
    }
}

void MainMenuBar::ventanaArchivo() {
    ImGui::SetNextWindowSizeConstraints(
        Editor::escalarConFuente({660, 440}),
        ImVec2(std::numeric_limits<float>::max(), std::numeric_limits<float>::max())
    );
    ImGui::SetNextWindowSize(Editor::escalarConFuente({760, 500}), ImGuiCond_FirstUseEver);

    if (ImGui::BeginPopupModal("Archivo", &enDialogoArchivo)) {
        const bool esGuardar = (modoDialogoArchivo == ModoDialogoArchivo::GuardarGrafo);
        const bool esDataset = (modoDialogoArchivo == ModoDialogoArchivo::AbrirDataset);
        const char *textoBoton = esGuardar ? "Guardar" : (esDataset ? "Abrir dataset" : "Abrir");
        const bool tienePadre = directorioActual.has_parent_path()
            && directorioActual.parent_path() != directorioActual;

        fs::path siguienteDir;
        bool ejecutarAccion = false;

        // Barra superior de navegación
        ImGui::BeginDisabled(!tienePadre);
        if (ImGui::Button("^ Subir")) {
            siguienteDir = directorioActual.parent_path();
        }
        ImGui::EndDisabled();
        tooltip("Sube a la carpeta padre.");

        ImGui::SameLine();

        ImGui::BeginDisabled(historialAtras.empty());
        if (ImGui::Button("<")) {
            const fs::path destino = historialAtras.back();
            historialAtras.pop_back();
            historialAdelante.push_back(directorioActual);
            navegarADirectorio(destino, false);
        }
        ImGui::EndDisabled();
        tooltip("Carpeta visitada anteriormente.");

        ImGui::SameLine();

        ImGui::BeginDisabled(historialAdelante.empty());
        if (ImGui::Button(">")) {
            const fs::path destino = historialAdelante.back();
            historialAdelante.pop_back();
            historialAtras.push_back(directorioActual);
            navegarADirectorio(destino, false);
        }
        ImGui::EndDisabled();
        tooltip("Carpeta siguiente del historial.");

        ImGui::SameLine();

        if (ImGui::Button("Refrescar")) {
            actualizarAccesosRapidos();
            actualizarDirectorio();
        }

        ImGui::SameLine();

        if (ImGui::Button(editandoRuta ? "Ver ruta" : "Ir a ruta...")) {
            editandoRuta = !editandoRuta;
            if (editandoRuta) {
                std::snprintf(bufferRutaDir, sizeof(bufferRutaDir), "%s", directorioActual.string().c_str());
            }
        }

        ImGui::SameLine();

        if (ImGui::Checkbox("Solo .graf", &soloArchivosGraf)) {
            actualizarDirectorio();
        }

        ImGui::SameLine();

        if (ImGui::Checkbox("Ocultos", &mostrarOcultos)) {
            actualizarDirectorio();
        }

        // Ruta interactiva (breadcrumbs clicables o campo de texto manual)
        if (editandoRuta) {
            ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - Editor::escalarConFuente(70.0f));
            const bool enterRuta = ImGui::InputText(
                "##RutaManual",
                bufferRutaDir,
                sizeof(bufferRutaDir),
                ImGuiInputTextFlags_EnterReturnsTrue
            );
            ImGui::SameLine();
            if (ImGui::Button("Ir") || enterRuta) {
                siguienteDir = fs::path(bufferRutaDir);
            }
        } else {
            const float anchoDisponible = ImGui::GetContentRegionAvail().x;
            const float paddingX = ImGui::GetStyle().FramePadding.x * 2.0f;
            const float separacion = 4.0f;
            float anchoEnLinea = 0.0f;

            fs::path acumulado;
            int idx = 0;

            ImGui::PushID("RutaBreadcrumbs");
            for (const auto &parte : directorioActual) {
                const string texto = parte.string();
                if (texto.empty()) { continue; }

                acumulado /= parte;
                const float anchoSeg = ImGui::CalcTextSize(texto.c_str()).x + paddingX;

                if (idx > 0 && (anchoEnLinea + separacion + anchoSeg) <= anchoDisponible) {
                    ImGui::SameLine(0.0f, separacion);
                    anchoEnLinea += separacion + anchoSeg;
                } else {
                    anchoEnLinea = anchoSeg;
                }

                ImGui::PushID(idx);
                if (ImGui::SmallButton(texto.c_str())) {
                    siguienteDir = acumulado;
                }
                ImGui::PopID();
                idx++;
            }
            ImGui::PopID();
        }

        ImGui::Separator();

        // Zona central: panel izquierdo de lugares + panel derecho de carpetas y archivos
        const float altoInferior = Editor::escalarConFuente(errorArchivo.empty() ? 95.0f : 130.0f);
        const float altoLista = std::max(
            Editor::escalarConFuente(160.0f),
            ImGui::GetContentRegionAvail().y - altoInferior
        );
        const float anchoLugares = Editor::escalarConFuente(180.0f);

        const ImGuiSelectableFlags flagsItem =
            ImGuiSelectableFlags_NoAutoClosePopups |
            ImGuiSelectableFlags_AllowDoubleClick;

        if (ImGui::BeginChild("Lugares", ImVec2(anchoLugares, altoLista), true)) {
            ImGui::TextDisabled("Lugares");
            ImGui::Separator();

            ImGui::PushID("AccesosRapidos");
            for (size_t i = 0; i < accesosRapidos.size(); i++) {
                ImGui::PushID(static_cast<int>(i));
                const bool activo = (directorioActual == accesosRapidos[i].second);
                if (ImGui::Selectable(accesosRapidos[i].first.c_str(), activo, ImGuiSelectableFlags_NoAutoClosePopups)) {
                    siguienteDir = accesosRapidos[i].second;
                }
                ImGui::PopID();
            }
            ImGui::PopID();
        }
        ImGui::EndChild();

        ImGui::SameLine();

        if (ImGui::BeginChild("ListaArchivos", ImVec2(0.0f, altoLista), true)) {
            if (tienePadre) {
                if (ImGui::Selectable("[DIR] ..", carpetaSeleccionada == "..", flagsItem)) {
                    carpetaSeleccionada = "..";
                    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                        siguienteDir = directorioActual.parent_path();
                    }
                }
            }

            ImGui::PushID("Carpetas");
            for (size_t i = 0; i < carpetasActuales.size(); i++) {
                ImGui::PushID(static_cast<int>(i));
                const string &carpeta = carpetasActuales[i];
                const string etiqueta = "[DIR] " + carpeta;
                const bool seleccionada = (carpetaSeleccionada == carpeta);

                if (ImGui::Selectable(etiqueta.c_str(), seleccionada, flagsItem)) {
                    carpetaSeleccionada = carpeta;
                    if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                        siguienteDir = directorioActual / carpeta;
                    }
                }
                ImGui::PopID();
            }
            ImGui::PopID();

            ImGui::PushID("Archivos");
            for (size_t i = 0; i < archivosActuales.size(); i++) {
                ImGui::PushID(static_cast<int>(i));
                const string &archivo = archivosActuales[i];
                const bool seleccionado = (archivo == bufferNombre);

                if (ImGui::Selectable(archivo.c_str(), seleccionado, flagsItem)) {
                    carpetaSeleccionada.clear();
                    errorArchivo.clear();
                    std::snprintf(bufferNombre, sizeof(bufferNombre), "%s", archivo.c_str());

                    if (!esGuardar && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                        ejecutarAccion = true;
                    }
                }
                ImGui::PopID();
            }
            ImGui::PopID();

            if (carpetasActuales.empty() && archivosActuales.empty()) {
                ImGui::TextDisabled("(Carpeta vacía)");
            }
        }
        ImGui::EndChild();

        // Zona inferior: nombre de archivo, error y botones
        ImGui::TextUnformatted("Archivo:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(-1.0f);

        if (ImGui::InputText(
                "##NombreArchivo",
                bufferNombre,
                sizeof(bufferNombre),
                ImGuiInputTextFlags_EnterReturnsTrue
            )) {
            ejecutarAccion = true;
        }

        if (!errorArchivo.empty()) {
            ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.35f, 0.35f, 1.0f));
            ImGui::TextWrapped("%s", errorArchivo.c_str());
            ImGui::PopStyleColor();
        }

        ImGui::Spacing();

        if (ImGui::Button(textoBoton)) {
            ejecutarAccion = true;
        }

        if (!carpetaSeleccionada.empty()) {
            ImGui::SameLine();
            if (ImGui::Button("Entrar en carpeta")) {
                siguienteDir = (carpetaSeleccionada == "..")
                    ? directorioActual.parent_path()
                    : (directorioActual / carpetaSeleccionada);
            }
        }

        ImGui::SameLine();

        if (ImGui::Button("Cancelar")) {
            enDialogoArchivo = false;
            ImGui::CloseCurrentPopup();
        }

        if (!siguienteDir.empty()) {
            navegarADirectorio(siguienteDir);
        }

        if (ejecutarAccion) {
       const string nombre(bufferNombre);
       if (nombre.empty()) {
           errorArchivo = "Introduce o selecciona un nombre de archivo.";
       } else {
           fs::path rutaDestino = directorioActual / nombre;
           if (esGuardar && !rutaDestino.has_extension()) {
               rutaDestino += ".graf";
           }

           bool ok = false;
           if (esGuardar) {
               ok = Editor::obtenerGrafo().guardarEnArchivo(rutaDestino.string(), errorArchivo);
               if (ok) { rutaActual = rutaDestino.string(); }
           } else if (esDataset) {
               ok = dataset.cargarDesdeArchivo(rutaDestino.string(), errorArchivo);
               if (ok) {
                   const auto &nombres = dataset.obtenerNombresVertices();
                   const string inicioDef = dataset.obtenerInicioSugerido()
                       ? *dataset.obtenerInicioSugerido()
                       : (nombres.empty() ? "" : nombres.front());
                   const string finDef = dataset.obtenerFinSugerido()
                       ? *dataset.obtenerFinSugerido()
                       : (nombres.size() >= 2 ? nombres.back() : inicioDef);

                   std::snprintf(bufferDatasetInicio, sizeof(bufferDatasetInicio), "%s", inicioDef.c_str());
                   std::snprintf(bufferDatasetFin, sizeof(bufferDatasetFin), "%s", finDef.c_str());

                   resultadoDataset = dataset.calcularRutaOptima(
                       bufferDatasetInicio,
                       bufferDatasetFin,
                       datasetNoDirigido
                   );
                   enVentanaDataset = true;
                   solicitarExpandirDataset = true;
               }
           } else {
               ok = Editor::obtenerGrafo().cargarDesdeArchivo(rutaDestino.string(), errorArchivo);
               if (ok) {
                   rutaActual = rutaDestino.string();
                   enRutaOptima = false;
               }
           }

           if (ok) {
               enDialogoArchivo = false;
               ImGui::CloseCurrentPopup();
           }
       }
   }

        if (!enDialogoArchivo) {
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

void MainMenuBar::ventanaDataset() {
    if (!enVentanaDataset) { return; }

    ImGui::SetNextWindowSize(Editor::escalarConFuente({560, 440}), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(
        Editor::escalarConFuente({340, 220}),
        ImVec2(std::numeric_limits<float>::max(), std::numeric_limits<float>::max())
    );

    if (solicitarExpandirDataset) {
        ImGui::SetNextWindowCollapsed(false, ImGuiCond_Always);
        solicitarExpandirDataset = false;
    }

    if (ImGui::Begin("Dataset - Ruta óptima (Dijkstra)", &enVentanaDataset)) {
        if (!dataset.estaCargado()) {
            ImGui::TextDisabled("No hay ningún dataset cargado.");
            if (ImGui::Button("Abrir dataset...")) {
                abrirDataSet();
            }
        } else {
            const string nombreArchivo = fs::path(dataset.obtenerRuta()).filename().string();
            ImGui::Text("Archivo: %s", nombreArchivo.c_str());
            ImGui::SameLine();
            if (ImGui::SmallButton("Cambiar...")) {
                abrirDataSet();
            }

            ImGui::TextDisabled(
                "Formato: %s | Vértices: %zu | Aristas: %zu | Carga: %.2f ms",
                dataset.obtenerFormato().c_str(),
                dataset.numVertices(),
                dataset.numAristas(),
                dataset.obtenerTiempoCargaMs()
            );

            ImGui::Separator();

            bool recalcular = false;
            const float anchoInput = Editor::escalarConFuente(140.0f);

            ImGui::TextUnformatted("Inicio:");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(anchoInput);
            if (ImGui::InputText("##DatasetInicio", bufferDatasetInicio, sizeof(bufferDatasetInicio), ImGuiInputTextFlags_EnterReturnsTrue)) {
                recalcular = true;
            }

            ImGui::SameLine();
            ImGui::TextUnformatted("Fin:");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(anchoInput);
            if (ImGui::InputText("##DatasetFin", bufferDatasetFin, sizeof(bufferDatasetFin), ImGuiInputTextFlags_EnterReturnsTrue)) {
                recalcular = true;
            }

            ImGui::SameLine();
            if (ImGui::Button("Intercambiar")) {
                char tmp[128];
                std::snprintf(tmp, sizeof(tmp), "%s", bufferDatasetInicio);
                std::snprintf(bufferDatasetInicio, sizeof(bufferDatasetInicio), "%s", bufferDatasetFin);
                std::snprintf(bufferDatasetFin, sizeof(bufferDatasetFin), "%s", tmp);
                recalcular = true;
            }

            if (ImGui::Button("Calcular ruta óptima")) {
                recalcular = true;
            }
            ImGui::SameLine();
            if (ImGui::Checkbox("Grafo no dirigido", &datasetNoDirigido)) {
                recalcular = true;
            }

            // Muestra unos pocos IDs de ejemplo para facilitar la selección
            const auto &nombres = dataset.obtenerNombresVertices();
            if (!nombres.empty()) {
                string muestra = "Nodos de ejemplo: ";
                const size_t limite = std::min<size_t>(nombres.size(), 6);
                for (size_t i = 0; i < limite; i++) {
                    if (i > 0) { muestra += ", "; }
                    muestra += nombres[i];
                }
                if (nombres.size() > limite) {
                    muestra += " ... " + nombres.back();
                }
                ImGui::TextDisabled("%s", muestra.c_str());
            }

            if (recalcular) {
                resultadoDataset = dataset.calcularRutaOptima(
                    bufferDatasetInicio,
                    bufferDatasetFin,
                    datasetNoDirigido
                );
            }

            ImGui::Separator();

            if (!resultadoDataset.mensajeError.empty()) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.35f, 0.35f, 1.0f));
                ImGui::TextWrapped("%s", resultadoDataset.mensajeError.c_str());
                ImGui::PopStyleColor();
            } else if (!resultadoDataset.encontrada) {
                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.95f, 0.65f, 0.25f, 1.0f));
                ImGui::TextWrapped(
                    "No existe ninguna ruta desde %s hasta %s (tiempo: %.3f ms).",
                    resultadoDataset.nombreInicio.c_str(),
                    resultadoDataset.nombreFin.c_str(),
                    resultadoDataset.tiempoCalculoMs
                );
                ImGui::PopStyleColor();
            } else {
                ImGui::Text(
                    "Inicio: %s  |  Fin: %s",
                    resultadoDataset.nombreInicio.c_str(),
                    resultadoDataset.nombreFin.c_str()
                );
                ImGui::Text(
                    "Peso total: %g  |  Tramos: %zu  |  Dijkstra: %.3f ms",
                    resultadoDataset.pesoTotal,
                    resultadoDataset.pesosCamino.size(),
                    resultadoDataset.tiempoCalculoMs
                );

                ImGui::Separator();

                string secuencia;
                const size_t maxNodosTexto = 30;
                const size_t totalNodos = resultadoDataset.nombresCamino.size();
                for (size_t i = 0; i < std::min(totalNodos, maxNodosTexto); i++) {
                    if (i > 0) { secuencia += " -> "; }
                    secuencia += resultadoDataset.nombresCamino[i];
                }
                if (totalNodos > maxNodosTexto) {
                    secuencia += " -> ... -> " + resultadoDataset.nombresCamino.back();
                }
                ImGui::TextWrapped("Camino: %s", secuencia.c_str());

                ImGui::Spacing();

                const ImGuiTableFlags flagsTabla =
                    ImGuiTableFlags_Borders |
                    ImGuiTableFlags_RowBg |
                    ImGuiTableFlags_ScrollY |
                    ImGuiTableFlags_SizingStretchProp;

                if (ImGui::BeginTable("DetalleRutaDataset", 3, flagsTabla)) {
                    ImGui::TableSetupScrollFreeze(0, 1);
                    ImGui::TableSetupColumn("Paso", ImGuiTableColumnFlags_WidthFixed);
                    ImGui::TableSetupColumn("Tramo");
                    ImGui::TableSetupColumn("Peso", ImGuiTableColumnFlags_WidthFixed);
                    ImGui::TableHeadersRow();

                    ImGuiListClipper clipper;
                    clipper.Begin(static_cast<int>(resultadoDataset.pesosCamino.size()));
                    while (clipper.Step()) {
                        for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++) {
                            const size_t idx = static_cast<size_t>(i);
                            ImGui::TableNextRow();

                            ImGui::TableSetColumnIndex(0);
                            ImGui::Text("%zu", idx + 1);

                            ImGui::TableSetColumnIndex(1);
                            ImGui::Text(
                                "%s -> %s",
                                resultadoDataset.nombresCamino[idx].c_str(),
                                resultadoDataset.nombresCamino[idx + 1].c_str()
                            );

                            ImGui::TableSetColumnIndex(2);
                            ImGui::Text("%g", resultadoDataset.pesosCamino[idx]);
                        }
                    }

                    ImGui::EndTable();
                }
            }
        }
    }

    ImGui::End();
}



MainMenuBar::MainMenuBar() 
    : enTutorial(false),
      enSelectorTema(false),
      enSelectorFuente(false),
      enTablaIncidencia(false),
      enRutaOptima(false),
      solicitarExpandirRuta(false),
      enVentanaDataset(false),
      solicitarExpandirDataset(false),
      enDialogoArchivo(false),
      modoDialogoArchivo(ModoDialogoArchivo::AbrirGrafo),
      solicitarPopupArchivo(false),
      soloArchivosGraf(false),
      mostrarOcultos(false),
      editandoRuta(false),
      rutaActual(),
      errorArchivo(),
      bufferNombre{},
      bufferRutaDir{},
      carpetaInicial(),
      directorioActual(),
      historialAtras(),
      historialAdelante(),
      carpetasActuales(),
      archivosActuales(),
      carpetaSeleccionada(),
      accesosRapidos(),
      dataset(),
      resultadoDataset(),
      datasetNoDirigido(false),
      bufferDatasetInicio{},
      bufferDatasetFin{}
{}

void MainMenuBar::draw() {
    bool abrirPopupTema = false;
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
            const bool hayVertice = Editor::obtenerGrafo().hayVerticeSeleccionado();
            const bool hayRuta = Editor::obtenerGrafo().hayInicioYFin();

            if (ImGui::MenuItem("Tabla de incidencia")) { enTablaIncidencia = true; }
            tooltip("Abre una ventana con la tabla de incidencia del grafo");

            // Desactivar cuando no hay inicio o fin
            if (ImGui::MenuItem("Ruta óptima", nullptr, false, hayRuta)) { rutaOptima(); }
            tooltip("Muestra la ruta óptima desde el vértice inicio al vértice fin");

            // Desactivar cuando no hay nodo seleccionado
            if (ImGui::MenuItem("Inicio", nullptr, false, hayVertice)) { inicio(); }
            tooltip("Establece un vértice como el inicio de la ruta");

            // Desactivar cuando no hay nodo seleccionado
            if (ImGui::MenuItem("Fin", nullptr, false, hayVertice)) { fin(); }
            tooltip("Establece un vértice como el fin de la ruta");

            ImGui::EndMenu();
        }

        if(ImGui::BeginMenu("Ventana")) {
            if (ImGui::MenuItem("Tema")) { abrirPopupTema = true; }
            tooltip("Permite elegir el tema de colores y el tema de interfaz");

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

    if (abrirPopupTema) {
        ImGui::OpenPopup("Selector de tema");
        enSelectorTema = true;
    }

    if (abrirPopupFuente) {
        ImGui::OpenPopup("Tamaño de fuente");
        enSelectorFuente = true;
    }

    if (solicitarPopupArchivo) {
        ImGui::OpenPopup("Archivo");
        enDialogoArchivo = true;
        solicitarPopupArchivo = false;
    }

    // Ventanas secundarias
    ventanaTutorial();
    ventanaTema();
    ventanaTamanoFuente();
    ventanaTablaIncidencia();
    ventanaRutaOptima();
    ventanaArchivo();
    ventanaDataset();
}
