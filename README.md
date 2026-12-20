# IA-Deco

Mod experimental para Geometry Dash construido con Geode y C++.

## Versiones objetivo

El proyecto mantiene dos ramas para preparar paquetes Android arm64 separados:

- **Geometry Dash 2.2081:** rama `main`, con Geode 5.11.2.
- **Geometry Dash 2.2091:** rama `gd-2.2091`, con Geode 6.1.0.

No mezcles los archivos `.geode` de una versión con la otra. Cada compilación debe instalarse en la versión correspondiente del juego y de Geode.

## Implementado en el repositorio

- Estructura inicial de proyecto Geode con CMake.
- Entrada de menú en la pantalla principal de Geometry Dash.
- Primer módulo C++ con dos presets conceptuales y un resumen textual de previsualización.
- Ajustes de estilo, densidad, intensidad de efectos y complejidad.

## Estilos iniciales

- **GRIEF-inspired:** atmósfera oscura, contraste alto y detalles densos.
- **TIDAL WAVE-inspired:** ambiente oceánico, tonos azules y efectos fluidos.

Son propuestas originales inspiradas en rasgos generales, no copias exactas de los niveles.

## Estado real

Esta es una **base de desarrollo**, no una versión terminada. El botón abre un panel informativo de prototipo y el motor todavía no lee layouts ni crea objetos de decoración dentro del editor. Tampoco hay todavía una previsualización gráfica, el botón GENERAR funcional ni un archivo instalable `.geode` validado.

## Próximas etapas

1. Confirmar que compilan las dos ramas Android arm64.
2. Crear la interfaz de selección de estilos y opciones.
3. Integrar lectura segura del layout del editor.
4. Implementar previsualización y generación de objetos.
5. Añadir cancelación y deshacer cuando sea viable.
6. Probar cada paquete en su versión exacta de Geometry Dash y Geode.

No se debe instalar como si fuera un mod terminado hasta que exista una compilación y pruebas satisfactorias.
