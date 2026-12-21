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


case $1 in

    "")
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

    *)
        echo "Error, las opciones validas para mk son format, tidy, tidy-fix, doc, clean y sin argumentos para compilar." >&2
        exit 1
    ;;

esac

exit 0