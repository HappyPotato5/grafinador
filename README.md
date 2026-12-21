# Grafinador
Grafinador es un editor de grafos, que permite dibujar grafos de todo tipo, guardarlos y procesar datasets.

## Funciones
+ Representación de grafos.
+ Guardado en ficheros .graf
+ Trazado del camino de menor coste con el algoritmo de Djistra.
+ Apertura de datasets para obtener el camino de menor coste entre dos puntos.
+ Representacion de datasets pequeños, los datasets pequeños tambien se dibujan.

## Tutorial
El tutorial se puede abrir en cualquier momento desde el menu *Ayuda*.

### Controles

| Acción | Control |
| :----- | :------ |
| Crear vértices | Doble click izquierdo |
| Crear aristas | Arrastrar de un vertice a otro manteniendo click derecho |
| Seleccionar vertices o aristas | Click izquierdo |
| Eliminar vertices o aristas | Seleccionar y Retroceso |

### Herramientas

| Herramienta | Descripción |
| :---------- | :---------- |
| Grafo dirigido | Alterna entre grafo dirigido o no dirigido |
| Tabla de incidencia | Muestra la tabla de incidencia del grafo |
| Ruta óptima | Muestra la ruta óptima entre el vertice inicio y el fin |
| Inicio | Marca el vértice seleccionado como inicio|
| Fin | Marca el vértice seleccionado como fin |

### Ventana

| Opción | Descripción |
| :----- | :---------- |
| Tema | Permite elegir el tema de interfaz y el tema de color |
| Tamaño de fuente | Permite cambiar el tamaño de fuente global de la app |

### Fichero

| Opción | Descripción |
| :----- | :---------- |
| Abrir archivo | Abre un archivo .graf o un dataset pequeño |
| Guardar como | Guarda el grafo en un fichero .graf |
| Guardar | Guarda el grafo |
| Abrir dataset | Abre un dataset para su procesado, sin dibujarlo |

## Dependencias

+ [GLFW](https://www.glfw.org)
+ [Dear ImGui](https://github.com/ocornut/imgui)
+ [OpenGL](https://www.opengl.org)
+ [CMake 3.25.0+](https://cmake.org)

## Guia de Compilación

1. Instalar [**CMake**](https://cmake.org), una versión igual o superior a la **3.25.0**.

---

### En Linux

2. Instalar las **librerias** necesarias para compilar **glfw**, [las mencionadas aquí](https://www.glfw.org/docs/latest/compile.html).
3. Es necesario tener un **compilador**, como **clang**, y un **sistema de construcción** como **makefile**.
3. Ejecutar el script `./mk` para compilar el proyecto.

---

### En Windows

2. Es necesario tener un **compilador**, como [MSVC](https://visualstudio.microsoft.com/downloads/). Y un **sistema de construcción** como [Ninja](https://ninja-build.org).
3. Ejecutar los comandos:

```bat
cmake -B build -G "Ninja"
cmake --build build
```

3. El **ejecutable** se encuentra dentro del directorio *build*.

## La herramienta mk

El programa viene con la utilidad `./mk` que facilita acciones recurrentes sobre el codigo, como llamar a clang-format, compilar, limpiar...

Pudes ver su uso proporcionandole la opción `-h` o `--help`;

## Documentación completa

Puede obtener la **documentación completa** ejecutando [Doxygen](https://www.doxygen.nl) con la configuracion del fichero "Doxygen".

O abriendo el fichero Referencia.pdf, si se le ha entregado uno junto a la copia de este programa.
