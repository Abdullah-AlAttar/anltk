

![example workflow](https://github.com/Abdullah-AlAttar/anltk/actions/workflows/c-cpp.yml/badge.svg)
![example workflow](https://github.com/Abdullah-AlAttar/anltk/actions/workflows/wheels.yml/badge.svg)
[![PyPI version](https://badge.fury.io/py/anltk.svg)](https://badge.fury.io/py/anltk)
[![License](https://img.shields.io/badge/License-Boost_1.0-lightblue.svg)](https://www.boost.org/LICENSE_1_0.txt)
[![Downloads](https://static.pepy.tech/personalized-badge/anltk?period=total&units=international_system&left_color=blue&right_color=orange&left_text=Downloads)](https://pepy.tech/project/anltk)

# Kit de Herramientas de Lenguaje Natural Árabe (ANLTK)

ANLTK es un conjunto de herramientas de procesamiento de lenguaje natural en árabe, desarrollado con un enfoque en la simplicidad y el rendimiento.

## ANLTK es una biblioteca de C++ con enlaces para Python

## Instalación

Para Python:

```
pip install anltk
```

## Compilación

Nota: Actualmente solo se ha probado en Linux. Las ruedas de Python precompiladas están disponibles para Linux, Windows y macOS en [pypi](https://pypi.org/project/anltk/)

### Dependencias

* [utfcpp](https://github.com/nemtrif/utfcpp.git), se descarga automáticamente.
* [utf8proc](https://github.com/JuliaStrings/utf8proc), se descarga automáticamente.
* Compilador de C++ que soporte c++17.
* Python3, [meson](https://mesonbuild.com/), [ninja](https://ninja-build.org/)
* [Task](https://taskfile.dev/) (opcional, para comandos de compilación simplificados)

### Compilación de la Biblioteca C++

```bash
git clone https://github.com/Abdullah-AlAttar/anltk.git
cd anltk/

# Usando taskfile (recomendado)
task configure
task build
task test

# O manualmente con meson
meson build --buildtype=release -Dbuild_tests=false
cd build
ninja
```

### Compilación de los Enlaces de Python

```bash
# Configuración completa (crea venv, instala dependencias, compila el paquete)
task py:setup

# O paso a paso:
task py:venv              # Crear entorno virtual
task py:deps              # Instalar dependencias de compilación
task py:install           # Instalar en modo de desarrollo

# Probar la instalación
task py:test              # Ejecutar pruebas rápidas

# Compilar rueda para distribución
task py:wheel             # Compilar paquete wheel

# Limpiar artefactos de compilación
task clean                # Limpiar todos los artefactos de compilación
```

### Compilación Manual de Python (sin taskfile)

```bash
python3 -m venv .venv
.venv/bin/pip install --upgrade pip meson-python build pybind11 ninja patchelf
.venv/bin/pip install -e .
```

## Ejemplos de Uso

### C++ API

```c++
#include "anltk/anltk.hpp"
#include <iostream>
#include <string>

int main()
{

    std::string ar_text = "أبجد هوز حطي كلمن سعفص قرشت ثخذ ضظغ";

    std::cout << anltk::transliterate(ar_text, anltk::CharMapping::AR2BW) << '\n';
    // >bjd hwz HTy klmn sEfS qr$t vx* DZg

    std::string text = "فَرَاشَةٌ مُلَوَّنَةٌ تَطِيْرُ في البُسْتَانِ، حُلْوَةٌ مُهَنْدَمَةٌ تُدْهِشُ الإِنْسَانَ.";

    std::cout << anltk::remove_tashkeel(text) << '\n';
    // فراشة ملونة تطير في البستان، حلوة مهندمة تدهش الإنسان.

    // El tercer parámetro es una stop_list, los caracteres en esta lista no se eliminarán
    std::cout << anltk::remove_non_alpha(text, " ") << '\n';
    // فراشة ملونة تطير في البستان حلوة مهندمة تدهش الإنسان

    anltk::TafqitOptions opts;
    std::cout<< anltk::tafqit(15000120, opts) <<'\n';
    // خمسة عشر مليونًا ومائة وعشرون
}

```

### Python API

```python
import anltk


ar = "أبجد هوز حطي كلمن سعفص قرشت ثخذ ضظغ"
bw = anltk.transliterate(ar, anltk.AR2BW)
print(bw)
# >bjd hwz HTy klmn sEfS qr$t vx* DZg

print(anltk.remove_tashkeel("فَرَاشَةٌ مُلَوَّنَةٌ تَطِيْرُ في البُسْتَانِ، حُلْوَةٌ مُهَنْدَمَةٌ تُدْهِشُ الإِنْسَانَ."))

# فراشة ملونة تطير في البستان، حلوة مهندمة تدهش الإنسان.

print(anltk.tafqit(15000120))
# خمسة عشر مليونًا ومائة وعشرون
```

**Para ver la lista de características, consulte [Features.md](Features.md)**

## Benchmarks

Procesamiento de un archivo que contiene 500,000 líneas, 6,787,731 palabras y 112,704,541 caracteres. La tarea consiste en eliminar diacríticos / transliterar a buckwalter

### **Transliteración Buckwatler**

| Método           | Tiempo          |   |   |
|------------------|-----------------|---|---|
| anltk python-api | 1.379 segundos  |   |   |
| python [camel_tools](https://github.com/CAMeL-Lab/camel_tools)  | 11.46 segundos  |   |   |

### **Eliminar Diacríticos**

| Método           | Tiempo          |   |   |
|------------------|-----------------|---|---|
| anltk python-api | 0.989 segundos  |   |   |
| python [camel_tools](https://github.com/CAMeL-Lab/camel_tools)   | 4.892 segundos  |   |   |
