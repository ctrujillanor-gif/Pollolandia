# Pollolandia S0-B v0.1: movimiento de unidades

Base esperada: rama s0-a, commit 29715b8, S0-A v0.1 validado en Windows. El parche se comprobó contra una reconstrucción local de los dos paquetes anteriores; `git apply --check` es la verificación final en el repositorio real. No modifica SDL3 ni la prueba gráfica inicial.

## Construir en x64 Native Tools Command Prompt

```bat
git apply --check Pollolandia_S0B_v0.1.patch
git apply Pollolandia_S0B_v0.1.patch
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release --target Pollolandia_S0 Pollolandia_Headless Pollolandia_SimTest Pollolandia_UnitsTest --parallel
ctest --test-dir build -C Release --output-on-failure
build\Release\Pollolandia_S0.exe
```

## Controles

- F1/F2/F3/F4/F5: reinicia el escenario con 50/100/250/500/1000 unidades. Inicio: centra cámara.
- Clic izquierdo: selección individual. Arrastrar clic izquierdo: selección grupal. Ctrl+A: todas las unidades, incluidas las que estén fuera de pantalla.
- Clic derecho en terreno transitable: orden de movimiento. Clic medio: coloca o retira obstáculo (marrón oscuro). No se permite colocar sobre una unidad o destino reservado. Agua y almacenes bloquean el paso. El panel superior y el pie no reciben órdenes.
- WASD/flechas, rueda: cámara y zoom. Espacio: pausa/reanuda. 1/2/4: velocidades. ESC: salir.
- Las órdenes de movimiento y edición del terreno se aplican al siguiente tick; en pausa esperan. Los cambios de población reinician el escenario y su reloj.

## Implementación

Identidades y celdas enteras, ocupación exclusiva por celda, rutas A* de cuatro vecinos con desempate estable, asignación de destinos únicos espaciados en una formación, replanteo ante ocupación dinámica y presupuesto de ocho planificaciones por tick. El orden de procesamiento rota por tick. El render interpola posiciones y reutiliza un atlas original de dos cuadros; no afecta la simulación. El mapa y reloj de S0-A se mantienen. Las unidades fuera de cámara se simulan igualmente. El hash incluye mapa, tick, obstáculos y estado de unidades y rutas. Todavía no registra/reproduce comandos de entrada ni persiste el estado; esas tareas son S0-D. No incorpora inventario, recolección ni combate; S0-C tratará la economía.

Los destinos son casillas libres cercanas al clic, no todas exactamente la misma casilla. Se reservan corredores de paso entre destinos. Un grupo puede tardar en calcular todas sus rutas. No hay garantía de que cualquier configuración de obstáculos o congestión permita llegar; las unidades esperan y reintentan. No se certifican colisiones continuas entre sprites; la exclusión comprobada es por celda lógica. Un clic en agua/almacén/obstáculo se rechaza. El panel indica cuántas unidades aceptaron la última orden y cuántas siguen con destino o esperan ruta.

## Validación local de desarrollo

- g++ C++20 (Linux): núcleo S0-A OK, headless 18000 ticks hash 57369db1396d7e22.
- S0B_Units: dos simulaciones con mismas órdenes; 1800 ticks por escenario, grupos 50/100/250/500/1000, todos se desplazan y llegan en el escenario fijo. Comprobación de hash e invariantes periódica; agua, obstáculo, cambio de orden y desvío comprobados.
- No se ha compilado SDL3/Win64 ni ejecutado la interfaz en este entorno; falta comprobación de MSVC, controles y métricas reales en PC.
- No se ha certificado presupuesto de RAM, FPS ni estabilidad de 30 minutos con economía activa. Esas pruebas integrales corresponden a S0-E.

## Aceptación manual

1. Inicio con 500, F1 y F5 cambian a 50 y 1000. F4 vuelve a 500.
2. Selección individual, grupal y Ctrl+A. Clic derecho en suelo libre: las unidades avanzan hasta completar o esperar si no hay paso.
3. Con F1 probar obstáculos a media ruta y retirar obstáculos. Intentar mover hacia agua y verificar rechazo. Sin superposición lógica.
4. Pausar: ticks y movimientos detenidos. Enviar orden en pausa, reanudar y observar la ejecución. Cambiar velocidad.
5. Mover cámara lejos y regresar: las unidades siguen avanzando. Cerrar con ESC.
6. Capturar FPS, working set, private memory, zoom, unidades visibles, ticks/s y número de unidades con destino durante movimiento de 500 unidades; repetir con 1000. Comparar a resolución/zoom equivalentes. El objetivo de 150 MiB no es resultado todavía.
