# IA-Deco

Proyecto experimental de un mod para Geometry Dash creado con Geode.

## Objetivo

Crear una herramienta de decoración asistida que permita seleccionar un layout del editor, elegir un estilo visual, previsualizar una propuesta y aplicarla con el botón **GENERAR**.

## Primeros estilos planeados

- **GRIEF-inspired:** ambiente oscuro, contraste alto, detalles y efectos densos.
- **TIDAL WAVE-inspired:** ambiente oceánico, composición amplia, tonos azules y efectos de agua.

Son estilos originales inspirados en rasgos visuales generales; no se pretende copiar exactamente los niveles originales.

## Flujo previsto

1. Seleccionar el layout.
2. Elegir un estilo.
3. Ajustar densidad, efectos y complejidad.
4. Ver una previsualización.
5. Pulsar **GENERAR** para aplicar la decoración.

## Estado actual

Este repositorio contiene por ahora la documentación inicial del proyecto. El mod funcional, la interfaz dentro del juego, el motor de decoración y el paquete instalable `.geode` todavía no están implementados ni compilados.

## Objetivo técnico

- Geode SDK y C++.
- Prioridad de compatibilidad: Geometry Dash 2.2081 en Android de 64 bits.
- Mantener intacto el layout original y permitir cancelar o deshacer cambios cuando sea técnicamente posible.

La compatibilidad y la compilación deberán verificarse con una compilación real antes de publicar un archivo instalable.
