# IA-Deco

Mod experimental para Geometry Dash construido con Geode y C++.

## Implementado en el repositorio

- Estructura inicial de proyecto Geode con CMake.
- Metadatos del mod para el objetivo inicial Geometry Dash 2.2081 (Android y Windows).
- Entrada de menú en la pantalla principal de Geometry Dash.
- Primer módulo C++ con los dos presets conceptuales y un resumen textual de previsualización.

## Estilos iniciales

- **GRIEF-inspired:** atmósfera oscura, contraste alto y detalles densos.
- **TIDAL WAVE-inspired:** ambiente oceánico, tonos azules y efectos fluidos.

Son propuestas originales inspiradas en rasgos generales, no copias exactas de los niveles.

## Estado real

Esta es una **base de desarrollo**, no una versión terminada. El botón abre un panel informativo de prototipo y el motor todavía no lee layouts ni crea objetos de decoración dentro del editor. Tampoco hay todavía una previsualización gráfica, el botón GENERAR funcional ni un archivo instalable `.geode`.

## Próximas etapas

1. Verificar compilación con la versión adecuada del Geode SDK.
2. Crear la interfaz de selección de estilos y opciones.
3. Integrar lectura segura del layout del editor.
4. Implementar previsualización y generación de objetos.
5. Añadir cancelación y deshacer cuando sea viable.
6. Compilar y probar el paquete Android arm64 en Geometry Dash 2.2081.

No se debe instalar como si fuera un mod terminado hasta que exista una compilación y pruebas satisfactorias.
