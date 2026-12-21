#include "main_menu_bar.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <iostream>
#include <iterator>
#include <limits>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "constantes.hpp"
#include "editor.hpp"
#include "imgui.h"

using namespace inador;
using inador::MainMenuBar;
using std::string;
namespace fs = std::filesystem;

/// @brief Informa de una función no implementada y lanza std::runtime_error.
void noImpl(const string& what) {
    string mensaje = "¡" + what + " no está implementado aún! ";

    std::cerr << mensaje << '\n';

    throw std::runtime_error(mensaje);
}

/// @brief Muestra mensaje si el ratón está sobre el último elemento.
void tooltip(const string& mensaje) {
    if (ImGui::IsItemHovered()) {
        ImGui::SetTooltip(mensaje.c_str());
    }
}

/// @brief Llama a accion con cada subdirectorio de base (si existe).
void paraCadaSubdirectorio(const fs::path& base,
                           const std::function<void(const fs::path&)>& accion) {
    std::error_code ec;
    if (!fs::exists(base, ec) || !fs::is_directory(base, ec)) {
        return;
    }
    fs::directory_iterator iter(
        base, fs::directory_options::skip_permission_denied, ec);
    for (fs::directory_iterator fin; iter != fin && !ec; iter.increment(ec)) {
        std::error_code ecSub;
        if (iter->is_directory(ecSub)) {
            accion(iter->path());
        }
    }
}

void MainMenuBar::actualizarAccesosRapidos() {
    accesosRapidos.clear();

    auto anadirSiExiste = [this](const string& etiqueta, const fs::path& ruta) {
        std::error_code ec;
        if (ruta.empty() || !fs::exists(ruta, ec) ||
            !fs::is_directory(ruta, ec)) {
            return;
        }
        const fs::path norm    = fs::weakly_canonical(ruta, ec);
        const fs::path destino = ec ? ruta : norm;
        const bool repetido    = std::ranges::any_of(
            accesosRapidos,
            [&](const auto& existente) { return existente.second == destino; });
        if (!repetido) {
            accesosRapidos.emplace_back(etiqueta, destino);
        }
    };
    auto anadirDiscos = [&](const fs::path& base) {
        paraCadaSubdirectorio(base, [&](const fs::path& disco) {
            anadirSiExiste("[Disco] " + disco.filename().string(), disco);
        });
    };

    std::error_code ec;
    if (carpetaInicial.empty()) {
        carpetaInicial = fs::current_path(ec);
    }
    anadirSiExiste("Proyecto", carpetaInicial);

    const char* homeEnv = std::getenv("HOME");
    if (homeEnv == nullptr) {
        homeEnv = std::getenv("USERPROFILE");
    }
    if ((homeEnv != nullptr) && homeEnv[0] != '\0') {
        const fs::path home(homeEnv);
        anadirSiExiste("Inicio (~)", home);
        for (const char* sub : {"Escritorio", "Desktop", "Documentos",
                                "Documents", "Descargas", "Downloads",}) {
            anadirSiExiste(sub, home / sub);
        }
    }

    if (!directorioActual.empty() && directorioActual.has_root_path()) {
        anadirSiExiste("Raíz (" + directorioActual.root_path().string() + ")",
                       directorioActual.root_path());
    } else {
        anadirSiExiste("Raíz (/)", fs::path("/"));
    }

    const char* userEnv = std::getenv("USER");
    if ((userEnv != nullptr) && userEnv[0] != '\0') {
        anadirDiscos(fs::path("/media") / userEnv);
    }
    anadirDiscos("/mnt");
}

void MainMenuBar::actualizarDirectorio() {
    carpetasActuales.clear();
    archivosActuales.clear();
    carpetaSeleccionada.clear();

    std::error_code ec;
    if (directorioActual.empty() || !fs::exists(directorioActual, ec)) {
        directorioActual = fs::current_path(ec);
    }

    std::snprintf(bufferRutaDir, sizeof(bufferRutaDir), "%s",
                  directorioActual.string().c_str());

    fs::directory_iterator it(
        directorioActual, fs::directory_options::skip_permission_denied, ec);
    if (ec) {
        errorArchivo = "No se pudo leer la carpeta: " + ec.message();
        return;
    }

    for (fs::directory_iterator fin; it != fin && !ec; it.increment(ec)) {
        const auto& entrada = *it;
        std::error_code ecEntrada;
        const string nombre = entrada.path().filename().string();

        if (!mostrarOcultos && !nombre.empty() && nombre[0] == '.') {
            continue;
        }

        if (entrada.is_directory(ecEntrada)) {
            carpetasActuales.push_back(nombre);
        } else if (entrada.is_regular_file(ecEntrada) &&
                   (!soloArchivosGraf ||
                    entrada.path().extension() == ".graf")) {
            archivosActuales.push_back(nombre);
        }
    }

    std::ranges::sort(carpetasActuales);
    std::ranges::sort(archivosActuales);
}

void MainMenuBar::navegarADirectorio(const fs::path& nuevoDir,
                                     bool registrarHistorial) {
    std::error_code ec;
    if (nuevoDir.empty() || !fs::exists(nuevoDir, ec) ||
        !fs::is_directory(nuevoDir, ec)) {
        errorArchivo = "La carpeta destino no existe o no es accesible.";
        return;
    }

    const fs::path normalizado = fs::weakly_canonical(nuevoDir, ec);
    const fs::path destino     = ec ? nuevoDir : normalizado;

    if (registrarHistorial && !directorioActual.empty() &&
        destino != directorioActual) {
        historialAtras.push_back(directorioActual);
        historialAdelante.clear();
    }

    directorioActual = destino;
    editandoRuta     = false;
    errorArchivo.clear();
    actualizarDirectorio();
}

void MainMenuBar::abrirArchivo() {
    modoDialogoArchivo = ModoDialogoArchivo::AbrirGrafo;
    editandoRuta       = false;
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
    editandoRuta       = false;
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
    std::snprintf(bufferNombre, sizeof(bufferNombre), "%s",
                  nombreInicial.c_str());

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
        editandoRuta       = false;
        historialAtras.clear();
        historialAdelante.clear();
        std::snprintf(bufferNombre, sizeof(bufferNombre), "%s",
                      p.filename().string().c_str());
        actualizarAccesosRapidos();
        actualizarDirectorio();
        solicitarPopupArchivo = true;
    }
}

void MainMenuBar::abrirDataSet() {
    modoDialogoArchivo = ModoDialogoArchivo::AbrirDataset;
    soloArchivosGraf   = false;
    editandoRuta       = false;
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

namespace {
/// @brief Camino como texto, abreviado si supera maxNodos nodos.
string secuenciaCamino(const std::vector<string>& camino,
                       size_t maxNodos = std::numeric_limits<size_t>::max()) {
    string secuencia;
    for (size_t i = 0; i < std::min(camino.size(), maxNodos); i++) {
        if (i > 0) {
            secuencia += " -> ";
        }
        secuencia += camino[i];
    }
    if (camino.size() > maxNodos) {
        secuencia += " -> ... -> " + camino.back();
    }
    return secuencia;
}

/// @brief Tabla con el paso, el tramo y el peso de cada tramo de una ruta.
void tablaDetalleRuta(const char* idTabla, const std::vector<string>& nombres,
                      const std::vector<float>& pesos) {
    const ImGuiTableFlags flagsTabla =
        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
        ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp;

    if (!ImGui::BeginTable(idTabla, 3, flagsTabla)) {
        return;
    }
    ImGui::TableSetupScrollFreeze(0, 1);
    ImGui::TableSetupColumn("Paso", ImGuiTableColumnFlags_WidthFixed);
    ImGui::TableSetupColumn("Tramo");
    ImGui::TableSetupColumn("Peso", ImGuiTableColumnFlags_WidthFixed);
    ImGui::TableHeadersRow();

    ImGuiListClipper clipper;
    clipper.Begin(static_cast<int>(pesos.size()));
    while (clipper.Step()) {
        for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++) {
            const size_t idx = static_cast<size_t>(i);
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::Text("%zu", idx + 1);
            ImGui::TableSetColumnIndex(1);
            ImGui::Text("%s -> %s", nombres[idx].c_str(),
                        nombres[idx + 1].c_str());
            ImGui::TableSetColumnIndex(2);
            ImGui::Text("%g", pesos[idx]);
        }
    }
    ImGui::EndTable();
}

/// @brief Matriz de adyacencia como tabla.
void tablaMatrizAdyacencia(const auto& tabla) {
    const int numColumnas = static_cast<int>(tabla.nombres.size()) + 1;
    const ImGuiTableFlags flags =
        ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
        ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY |
        ImGuiTableFlags_SizingFixedFit;

    if (!ImGui::BeginTable("MatrizAdyacencia", numColumnas, flags)) {
        return;
    }
    ImGui::TableSetupScrollFreeze(1, 1);
    ImGui::TableSetupColumn("Origen \\ Dest.",
                            ImGuiTableColumnFlags_WidthFixed);
    for (const auto& nombre : tabla.nombres) {
        ImGui::TableSetupColumn(nombre.c_str());
    }
    ImGui::TableHeadersRow();

    for (size_t fila = 0; fila < tabla.nombres.size(); fila++) {
        ImGui::TableNextRow();
        ImGui::TableSetColumnIndex(0);
        ImGui::TextUnformatted(tabla.nombres[fila].c_str());

        for (size_t col = 0; col < tabla.nombres.size(); col++) {
            ImGui::TableSetColumnIndex(static_cast<int>(col) + 1);
            const std::optional<float>& peso = tabla.matriz[fila][col];
            if (peso) {
                ImGui::Text("%g", *peso);
            } else {
                ImGui::TextDisabled("-");
            }
        }
    }
    ImGui::EndTable();
}

/// @brief Texto con el nombre o "-" si está vacío.
const char* nombreOGuion(const string& nombre) {
    return nombre.empty() ? "-" : nombre.c_str();
}

/// @brief Contenido de la ventana de ruta óptima del grafo.
void mostrarResultadoRuta(const auto& resultado) {
    ImGui::Text("Inicio: %s", nombreOGuion(resultado.nombreInicio));
    ImGui::SameLine();
    ImGui::TextDisabled("|");
    ImGui::SameLine();
    ImGui::Text("Fin: %s", nombreOGuion(resultado.nombreFin));
    ImGui::Separator();

    if (!resultado.mensajeError.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, COLOR_ERROR);
        ImGui::TextWrapped("%s", resultado.mensajeError.c_str());
        ImGui::PopStyleColor();
        return;
    }
    if (!resultado.encontrada) {
        ImGui::PushStyleColor(ImGuiCol_Text, COLOR_AVISO);
        ImGui::TextWrapped("No existe ninguna ruta desde %s hasta %s.",
                           resultado.nombreInicio.c_str(),
                           resultado.nombreFin.c_str());
        ImGui::PopStyleColor();
        return;
    }

    ImGui::Text("Peso total: %g", resultado.pesoTotal);
    ImGui::Text("Tramos: %zu", resultado.pesosCamino.size());
    ImGui::Separator();
    ImGui::TextUnformatted("Camino más corto:");
    ImGui::TextWrapped("%s", secuenciaCamino(resultado.nombresCamino).c_str());
    ImGui::Spacing();
    tablaDetalleRuta("DetalleRutaOptima", resultado.nombresCamino,
                     resultado.pesosCamino);
}
}  // namespace

void MainMenuBar::ventanaTablaIncidencia() {
    if (!enTablaIncidencia) {
        return;
    }

    ImGui::SetNextWindowSize(Editor::escalarConFuente(TAM_INCIDENCIA),
                             ImGuiCond_FirstUseEver);

    if (ImGui::Begin("Matriz de adyacencia", &enTablaIncidencia)) {
        const auto tabla = Editor::obtenerGrafo().obtenerMatrizAdyacencia();
        if (tabla.nombres.empty()) {
            ImGui::Text("El grafo no tiene vértices.");
        } else {
            tablaMatrizAdyacencia(tabla);
        }
    }

    ImGui::End();
}

void MainMenuBar::ventanaRutaOptima() {
    if (!enRutaOptima) {
        return;
    }

    ImGui::SetNextWindowSize(Editor::escalarConFuente(TAM_VENT_RUTA),
                             ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(
        Editor::escalarConFuente(TAM_MIN_RUTA),
        ImVec2(std::numeric_limits<float>::max(),
               std::numeric_limits<float>::max()));

    if (solicitarExpandirRuta) {
        ImGui::SetNextWindowCollapsed(false, ImGuiCond_Always);
        solicitarExpandirRuta = false;
    }

    if (ImGui::Begin("Ruta óptima (Dijkstra)", &enRutaOptima)) {
        mostrarResultadoRuta(Editor::obtenerGrafo().obtenerResultadoRuta());
    }

    ImGui::End();

    if (!enRutaOptima) {
        Editor::obtenerGrafo().limpiarRutaOptima();
    }
}

void MainMenuBar::rutaOptima() {
    Editor::obtenerGrafo().rutaMasRapida();
    enRutaOptima          = true;
    solicitarExpandirRuta = true;
}

void MainMenuBar::inicio() { Editor::obtenerGrafo().establecerInicio(); }

void MainMenuBar::fin() { Editor::obtenerGrafo().establecerFin(); }

void MainMenuBar::ventanaTema() {
    if (ImGui::BeginPopupModal("Selector de tema", &enSelectorTema,
                               ImGuiWindowFlags_NoResize)) {
        ImGui::SetWindowSize(Editor::escalarConFuente(TAM_TEMA));

        int* const temaColor = &Editor::instancia()->temaColorNuevo;
        int* const temaGui   = &Editor::instancia()->temaGuiNuevo;

        const float tamanoTexto = Editor::escalarConFuente(250);
        const float tamanoCombo = Editor::escalarConFuente(200);

        ImGui::Text("Tema de color:");
        ImGui::SameLine(tamanoTexto);

        ImGui::SetNextItemWidth(tamanoCombo);
        ImGui::Combo("##TemaColor", temaColor, NOMBRES_TEMAS_COLOR,
                     static_cast<int>(std::size(NOMBRES_TEMAS_COLOR)));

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
    if (ImGui::BeginPopupModal("Tamaño de fuente", &enSelectorFuente,
                               ImGuiWindowFlags_NoResize)) {
        ImGui::SetWindowSize(Editor::escalarConFuente(TAM_FUENTE));

        ImGui::Text("Tamaño: ");
        ImGui::SameLine();

        ImGui::SetNextItemWidth(Editor::escalarConFuente(ANCHO_INPUT_FUENTE));
        ImGui::InputFloat("##Tamaño IN", &Editor::instancia()->tamanoFuente, 0,
                          0, "%g");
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
        ImGui::Text(
            "Arrastra con click izquierdo para mover un vértice o el "
            "lienzo.\n");
        ImGui::Text("Haz zoom con la rueda del ratón.\n");
        ImGui::Text(
            "Elimínalos seleccionándolos y pulsando delete o backspace.\n");
        ImGui::Text("Únelos arrastrando con click derecho de uno a otro.\n");
        ImGui::Text(
            "Cambia las ponderaciones (>= 0) con doble click sobre el peso.\n");
        ImGui::Text(
            "Marca o desmarca el inicio y fin desde Herramientas -> Inicio / "
            "Fin.\n");
        ImGui::Text(
            "Consulta la matriz de adyacencia ponderada en Herramientas -> "
            "Tabla de incidencia.\n");
        ImGui::Text(
            "Abre y guarda grafos (.graf) desde Fichero -> Abrir archivo, "
            "Guardar Como y Guardar.\n");
        ImGui::Text(
            "Cambia colores, interfaz y escala desde Ventana -> Tema y Tamaño "
            "fuente.\n");
        ImGui::Text(
            "Analiza grafos grandes sin dibujarlos desde Fichero -> Abrir "
            "dataset. Fichero -> Abrir archivo también lee DIMACS y listas de "
            "aristas pequeños (hasta 500 vértices) y los dibuja.\n");
        ImGui::Text(
            "Calcula y resalta el camino más corto (Dijkstra) en Herramientas "
            "-> Ruta óptima.\n");

        ImGui::End();
    }
}

void MainMenuBar::barraNavegacionArchivo(fs::path& siguienteDir) {
    const bool tienePadre = directorioActual.has_parent_path() &&
                            directorioActual.parent_path() != directorioActual;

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
            std::snprintf(bufferRutaDir, sizeof(bufferRutaDir), "%s",
                          directorioActual.string().c_str());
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
}

void MainMenuBar::rutaInteractivaArchivo(fs::path& siguienteDir) {
    if (editandoRuta) {
        ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x -
                                Editor::escalarConFuente(ANCHO_BOTON_IR));
        const bool enterRuta = ImGui::InputText(
            "##RutaManual", bufferRutaDir, sizeof(bufferRutaDir),
            ImGuiInputTextFlags_EnterReturnsTrue);
        ImGui::SameLine();
        if (ImGui::Button("Ir") || enterRuta) {
            siguienteDir = fs::path(bufferRutaDir);
        }
        return;
    }

    const float anchoDisponible = ImGui::GetContentRegionAvail().x;
    const float paddingX        = ImGui::GetStyle().FramePadding.x * 2.0F;
    const float separacion      = 4.0F;
    float anchoEnLinea          = 0.0F;

    fs::path acumulado;
    int idx = 0;

    ImGui::PushID("RutaBreadcrumbs");
    for (const auto& parte : directorioActual) {
        const string texto = parte.string();
        if (texto.empty()) {
            continue;
        }

        acumulado            /= parte;
        const float anchoSeg  = ImGui::CalcTextSize(texto.c_str()).x + paddingX;

        if (idx > 0 &&
            (anchoEnLinea + separacion + anchoSeg) <= anchoDisponible) {
            ImGui::SameLine(0.0F, separacion);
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

void MainMenuBar::panelLugares(fs::path& siguienteDir, float altoLista) {
    const float anchoLugares = Editor::escalarConFuente(180.0F);
    if (ImGui::BeginChild("Lugares", ImVec2(anchoLugares, altoLista), 1)) {
        ImGui::TextDisabled("Lugares");
        ImGui::Separator();

        ImGui::PushID("AccesosRapidos");
        for (size_t i = 0; i < accesosRapidos.size(); i++) {
            ImGui::PushID(static_cast<int>(i));
            const bool activo = (directorioActual == accesosRapidos[i].second);
            if (ImGui::Selectable(accesosRapidos[i].first.c_str(), activo,
                                  ImGuiSelectableFlags_NoAutoClosePopups)) {
                siguienteDir = accesosRapidos[i].second;
            }
            ImGui::PopID();
        }
        ImGui::PopID();
    }
    ImGui::EndChild();
}

void MainMenuBar::listarCarpetas(fs::path& siguienteDir) {
    const bool tienePadre = directorioActual.has_parent_path() &&
                            directorioActual.parent_path() != directorioActual;
    if (tienePadre && ImGui::Selectable("[DIR] ..", carpetaSeleccionada == "..",
                                        FLAGS_ITEM)) {
        carpetaSeleccionada = "..";
        if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
            siguienteDir = directorioActual.parent_path();
        }
    }

    ImGui::PushID("Carpetas");
    for (size_t i = 0; i < carpetasActuales.size(); i++) {
        ImGui::PushID(static_cast<int>(i));
        const string& carpeta = carpetasActuales[i];
        const string etiqueta = "[DIR] " + carpeta;
        if (ImGui::Selectable(etiqueta.c_str(), carpetaSeleccionada == carpeta,
                              FLAGS_ITEM)) {
            carpetaSeleccionada = carpeta;
            if (ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                siguienteDir = directorioActual / carpeta;
            }
        }
        ImGui::PopID();
    }
    ImGui::PopID();
}

void MainMenuBar::listarArchivos(bool esGuardar, bool& ejecutarAccion) {
    ImGui::PushID("Archivos");
    for (size_t i = 0; i < archivosActuales.size(); i++) {
        ImGui::PushID(static_cast<int>(i));
        const string& archivo = archivosActuales[i];
        if (ImGui::Selectable(archivo.c_str(), archivo == bufferNombre,
                              FLAGS_ITEM)) {
            carpetaSeleccionada.clear();
            errorArchivo.clear();
            std::snprintf(bufferNombre, sizeof(bufferNombre), "%s",
                          archivo.c_str());
            if (!esGuardar &&
                ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                ejecutarAccion = true;
            }
        }
        ImGui::PopID();
    }
    ImGui::PopID();
}

void MainMenuBar::panelListaArchivos(fs::path& siguienteDir, bool esGuardar,
                                     bool& ejecutarAccion, float altoLista) {
    if (ImGui::BeginChild("ListaArchivos", ImVec2(0.0F, altoLista), 1)) {
        listarCarpetas(siguienteDir);
        listarArchivos(esGuardar, ejecutarAccion);
        if (carpetasActuales.empty() && archivosActuales.empty()) {
            ImGui::TextDisabled("(Carpeta vacía)");
        }
    }
    ImGui::EndChild();
}

void MainMenuBar::zonaInferiorArchivo(const char* textoBoton,
                                      fs::path& siguienteDir,
                                      bool& ejecutarAccion) {
    ImGui::TextUnformatted("Archivo:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(-1.0F);

    if (ImGui::InputText("##NombreArchivo", bufferNombre, sizeof(bufferNombre),
                         ImGuiInputTextFlags_EnterReturnsTrue)) {
        ejecutarAccion = true;
    }

    if (!errorArchivo.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, COLOR_ERROR);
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
}

void MainMenuBar::abrirDatasetCargado() {
    const auto& nombres = dataset.obtenerNombresVertices();
    string inicioDef    = nombres.empty() ? "" : nombres.front();
    if (dataset.obtenerInicioSugerido()) {
        inicioDef = *dataset.obtenerInicioSugerido();
    }
    string finDef = (nombres.size() >= 2) ? nombres.back() : inicioDef;
    if (dataset.obtenerFinSugerido()) {
        finDef = *dataset.obtenerFinSugerido();
    }

    std::snprintf(bufferDatasetInicio, sizeof(bufferDatasetInicio), "%s",
                  inicioDef.c_str());
    std::snprintf(bufferDatasetFin, sizeof(bufferDatasetFin), "%s",
                  finDef.c_str());

    resultadoDataset = dataset.calcularRutaOptima(
        bufferDatasetInicio, bufferDatasetFin, datasetNoDirigido);
    enVentanaDataset         = true;
    solicitarExpandirDataset = true;
}

bool MainMenuBar::procesarRutaArchivo(const fs::path& rutaDestino,
                                      bool esGuardar, bool esDataset) {
    bool exito = false;
    if (esGuardar) {
        exito = Editor::obtenerGrafo().guardarEnArchivo(rutaDestino.string(),
                                                        errorArchivo);
        if (exito) {
            rutaActual = rutaDestino.string();
        }
    } else if (esDataset) {
        exito = dataset.cargarDesdeArchivo(rutaDestino.string(), errorArchivo);
        if (exito) {
            abrirDatasetCargado();
        }
    } else {
        exito = Editor::obtenerGrafo().cargarDesdeArchivo(rutaDestino.string(),
                                                          errorArchivo);
        if (exito) {
            rutaActual   = rutaDestino.string();
            enRutaOptima = false;
        }
    }
    return exito;
}

void MainMenuBar::ejecutarAccionArchivo(bool esGuardar, bool esDataset) {
    const string nombre(bufferNombre);
    if (nombre.empty()) {
        errorArchivo = "Introduce o selecciona un nombre de archivo.";
        return;
    }

    fs::path rutaDestino = directorioActual / nombre;
    if (esGuardar && !rutaDestino.has_extension()) {
        rutaDestino += ".graf";
    }

    if (procesarRutaArchivo(rutaDestino, esGuardar, esDataset)) {
        enDialogoArchivo = false;
        ImGui::CloseCurrentPopup();
    }
}

void MainMenuBar::ventanaArchivo() {
    ImGui::SetNextWindowSizeConstraints(
        Editor::escalarConFuente(TAM_MIN_ARCHIVO),
        ImVec2(std::numeric_limits<float>::max(),
               std::numeric_limits<float>::max()));
    ImGui::SetNextWindowSize(Editor::escalarConFuente(TAM_ARCHIVO),
                             ImGuiCond_FirstUseEver);

    if (!ImGui::BeginPopupModal("Archivo", &enDialogoArchivo)) {
        return;
    }

    const bool esGuardar =
        (modoDialogoArchivo == ModoDialogoArchivo::GuardarGrafo);
    const bool esDataset =
        (modoDialogoArchivo == ModoDialogoArchivo::AbrirDataset);
    const char* textoBoton = "Abrir";
    if (esGuardar) {
        textoBoton = "Guardar";
    } else if (esDataset) {
        textoBoton = "Abrir dataset";
    }

    fs::path siguienteDir;
    bool ejecutarAccion = false;

    barraNavegacionArchivo(siguienteDir);
    rutaInteractivaArchivo(siguienteDir);
    ImGui::Separator();

    // Zona central: panel izquierdo de lugares + panel derecho de archivos
    const float altoInferior =
        Editor::escalarConFuente(errorArchivo.empty() ? 95.0F : 130.0F);
    const float altoLista =
        std::max(Editor::escalarConFuente(160.0F),
                 ImGui::GetContentRegionAvail().y - altoInferior);

    panelLugares(siguienteDir, altoLista);
    ImGui::SameLine();
    panelListaArchivos(siguienteDir, esGuardar, ejecutarAccion, altoLista);

    zonaInferiorArchivo(textoBoton, siguienteDir, ejecutarAccion);

    if (!siguienteDir.empty()) {
        navegarADirectorio(siguienteDir);
    }
    if (ejecutarAccion) {
        ejecutarAccionArchivo(esGuardar, esDataset);
    }
    if (!enDialogoArchivo) {
        ImGui::CloseCurrentPopup();
    }

    ImGui::EndPopup();
}

namespace {
/// @brief Texto con unos pocos nombres de ejemplo para facilitar la selección.
string muestraNodos(const std::vector<string>& nombres) {
    string muestra      = "Nodos de ejemplo: ";
    const size_t limite = std::min(nombres.size(), LIMITE_MUESTRA);
    for (size_t i = 0; i < limite; i++) {
        if (i > 0) {
            muestra += ", ";
        }
        muestra += nombres[i];
    }
    if (nombres.size() > limite) {
        muestra += " ... " + nombres.back();
    }
    return muestra;
}
}  // namespace

void MainMenuBar::controlesDataset() {
    bool recalcular        = false;
    const float anchoInput = Editor::escalarConFuente(140.0F);

    ImGui::TextUnformatted("Inicio:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(anchoInput);
    if (ImGui::InputText("##DatasetInicio", bufferDatasetInicio,
                         sizeof(bufferDatasetInicio),
                         ImGuiInputTextFlags_EnterReturnsTrue)) {
        recalcular = true;
    }

    ImGui::SameLine();
    ImGui::TextUnformatted("Fin:");
    ImGui::SameLine();
    ImGui::SetNextItemWidth(anchoInput);
    if (ImGui::InputText("##DatasetFin", bufferDatasetFin,
                         sizeof(bufferDatasetFin),
                         ImGuiInputTextFlags_EnterReturnsTrue)) {
        recalcular = true;
    }

    ImGui::SameLine();
    if (ImGui::Button("Intercambiar")) {
        char tmp[TAM_VERTICE];
        std::snprintf(tmp, sizeof(tmp), "%s", bufferDatasetInicio);
        std::snprintf(bufferDatasetInicio, sizeof(bufferDatasetInicio), "%s",
                      bufferDatasetFin);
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

    const auto& nombres = dataset.obtenerNombresVertices();
    if (!nombres.empty()) {
        ImGui::TextDisabled("%s", muestraNodos(nombres).c_str());
    }

    if (recalcular) {
        resultadoDataset = dataset.calcularRutaOptima(
            bufferDatasetInicio, bufferDatasetFin, datasetNoDirigido);
    }
}

void MainMenuBar::mostrarResultadoDataset() const {
    if (!resultadoDataset.mensajeError.empty()) {
        ImGui::PushStyleColor(ImGuiCol_Text, COLOR_ERROR);
        ImGui::TextWrapped("%s", resultadoDataset.mensajeError.c_str());
        ImGui::PopStyleColor();
        return;
    }
    if (!resultadoDataset.encontrada) {
        ImGui::PushStyleColor(ImGuiCol_Text, COLOR_AVISO);
        ImGui::TextWrapped(
            "No existe ninguna ruta desde %s hasta %s (tiempo: %.3f ms).",
            resultadoDataset.nombreInicio.c_str(),
            resultadoDataset.nombreFin.c_str(),
            resultadoDataset.tiempoCalculoMs);
        ImGui::PopStyleColor();
        return;
    }

    ImGui::Text("Inicio: %s  |  Fin: %s", resultadoDataset.nombreInicio.c_str(),
                resultadoDataset.nombreFin.c_str());
    ImGui::Text("Peso total: %g  |  Tramos: %zu  |  Dijkstra: %.3f ms",
                resultadoDataset.pesoTotal, resultadoDataset.pesosCamino.size(),
                resultadoDataset.tiempoCalculoMs);
    ImGui::Separator();

    ImGui::TextWrapped(
        "Camino: %s",
        secuenciaCamino(resultadoDataset.nombresCamino, MAX_NODOS_TEXTO)
            .c_str());
    ImGui::Spacing();
    tablaDetalleRuta("DetalleRutaDataset", resultadoDataset.nombresCamino,
                     resultadoDataset.pesosCamino);
}

void MainMenuBar::ventanaDataset() {
    if (!enVentanaDataset) {
        return;
    }

    ImGui::SetNextWindowSize(Editor::escalarConFuente(TAM_DATASET),
                             ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(
        Editor::escalarConFuente(TAM_MIN_DATASET),
        ImVec2(std::numeric_limits<float>::max(),
               std::numeric_limits<float>::max()));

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
            const string nombreArchivo =
                fs::path(dataset.obtenerRuta()).filename().string();
            ImGui::Text("Archivo: %s", nombreArchivo.c_str());
            ImGui::SameLine();
            if (ImGui::SmallButton("Cambiar...")) {
                abrirDataSet();
            }

            ImGui::TextDisabled(
                "Formato: %s | Vértices: %zu | Aristas: %zu | Carga: %.2f ms",
                dataset.obtenerFormato().c_str(), dataset.numVertices(),
                dataset.numAristas(), dataset.obtenerTiempoCargaMs());

            ImGui::Separator();
            controlesDataset();
            ImGui::Separator();
            mostrarResultadoDataset();
        }
    }

    ImGui::End();
}

MainMenuBar::MainMenuBar()
    : carpetaInicial(),
      directorioActual(),

      resultadoDataset() {}

namespace {
/// @brief Elemento de menú con tooltip; true si se pulsó.
bool itemMenu(const char* etiqueta, const string& ayuda, bool activo = true) {
    const bool pulsado = ImGui::MenuItem(etiqueta, nullptr, false, activo);
    tooltip(ayuda);
    return pulsado;
}
}  // namespace

void MainMenuBar::menuFichero() {
    if (!ImGui::BeginMenu("Fichero")) {
        return;
    }
    if (itemMenu("Abrir archivo", "Abre un grafo desde un archivo.")) {
        abrirArchivo();
    }
    if (itemMenu("Guardar Como",
                 "Guarda el grafo en el fichero especificado.")) {
        guardarComo();
    }
    if (itemMenu("Guardar",
                 "Guarda el grafo en el ultimo archivo donde se guardo.")) {
        guardar();
    }
    if (itemMenu("Abrir dataset", "Abre un dataset para procesarlo")) {
        abrirDataSet();
    }
    ImGui::EndMenu();
}

void MainMenuBar::menuHerramientas() {
    if (!ImGui::BeginMenu("Herramientas")) {
        return;
    }
    auto& grafo           = Editor::obtenerGrafo();
    const bool hayVertice = grafo.hayVerticeSeleccionado();
    const bool hayRuta    = grafo.hayInicioYFin();

    if (ImGui::MenuItem("Grafo dirigido", nullptr, grafo.esDirigido())) {
        grafo.establecerDirigido(!grafo.esDirigido());
    }
    tooltip(
        "Si se desactiva, las aristas se pueden recorrer en ambos "
        "sentidos (ruta óptima) y se dibujan sin flecha");

    if (itemMenu("Tabla de incidencia",
                 "Abre una ventana con la tabla de incidencia del grafo")) {
        enTablaIncidencia = true;
    }
    // Desactivados cuando no hay inicio/fin o nodo seleccionado
    if (itemMenu("Ruta óptima",
                 "Muestra la ruta óptima desde el vértice inicio al vértice "
                 "fin",
                 hayRuta)) {
        rutaOptima();
    }
    if (itemMenu("Inicio", "Establece un vértice como el inicio de la ruta",
                 hayVertice)) {
        inicio();
    }
    if (itemMenu("Fin", "Establece un vértice como el fin de la ruta",
                 hayVertice)) {
        fin();
    }
    ImGui::EndMenu();
}

void MainMenuBar::menuVentana(bool& abrirPopupTema, bool& abrirPopupFuente) {
    if (!ImGui::BeginMenu("Ventana")) {
        return;
    }
    if (itemMenu("Tema",
                 "Permite elegir el tema de colores y el tema de interfaz")) {
        abrirPopupTema = true;
    }
    if (itemMenu("Tamaño fuente",
                 "Permite hacer la letra más grande o pequeña")) {
        abrirPopupFuente = true;
    }
    ImGui::EndMenu();
}

void MainMenuBar::menuAyuda() {
    if (!ImGui::BeginMenu("Ayuda")) {
        return;
    }
    if (itemMenu("Tutorial", "Muestra el tutorial de nuevo")) {
        enTutorial = true;
    }
    ImGui::EndMenu();
}

void MainMenuBar::draw() {
    bool abrirPopupTema   = false;
    bool abrirPopupFuente = false;

    if (ImGui::BeginMainMenuBar()) {
        menuFichero();
        menuHerramientas();
        menuVentana(abrirPopupTema, abrirPopupFuente);
        menuAyuda();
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
        enDialogoArchivo      = true;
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
