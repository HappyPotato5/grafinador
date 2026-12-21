#!/bin/bash

proy_dir=$(dirname "${BASH_SOURCE[0]}")

cd $proy_dir



build() {
    cmake -B build
    cmake --build build
}

clean() {
    rm -rf ../grafinador/build
    rm -rf ../grafinador/doxygen
    rm -f ../grafinador/grafinador.tar.gz
}

doc() {
    doxygen Doxygen
    make -C doxygen/latex
}

SOURCES=$(echo main.cpp src/**.cpp include/**.hpp)

format() {
    clang-format -i $SOURCES
}

tidy() {
    clang-tidy -p build $SOURCES $1
}

mktar() {
    tar -czvf grafinador.tar.gz --exclude="./build" --exclude="./.*/" **
}

helpmk() {
    cat <<EOF
Uso: 
    ./mk
    ./mk [MODO]
    ./mk -h | --help

Una herramienta que simplifica la compilación del proyecto.

Si no se especifica [MODO] la accion por defecto es build.

Modo:
    build         Construye la aplicación y la compila.
    clean         Limpia el proyecto quitando compilaciones y archivos generados.
    doc           Crea la documentacion de doxygen usando el fichero Doxygen.
    format        Llama a clang-format usando la configuración en .clang-format.
    tidy          LLama a clang-tidy y muestra los errores que surjan usando la configuracion en .clang-tidy.
    tidy-fix      Hace los mismo que tidy, pero arregla los errores posibles.
    tar           Comprime el proyecto omitiendo .git

Opciones:
    -h, --h       Muestra este mensaje de ayuda.
EOF
}


case $1 in

    -h)
        helpmk
    ;;

    --help)
        helpmk
    ;;

    "")
        build
    ;;

    build)
        build
    ;;

    clean)
        clean
    ;;

    doc)
        doc
    ;;

    format)
        format
    ;;

    tidy)
        build
        tidy
    ;;

    tidy-fix)
        build
        tidy --fix
    ;;

    tar)
        mktar
    ;;

    *)
        helpmk >&2
        exit 1
    ;;

esac

exit 0