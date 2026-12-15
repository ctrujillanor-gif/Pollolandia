# Pollolandia S0-A v0.1

Base prevista: rama s0-a, commit 5a9df9f. Conserva Pollolandia_SDL_Test y SDL 3.4.20.

## Construcción (x64 Native Tools Command Prompt)

```bat
cmake -S . -B build -G "Visual Studio 18 2026" -A x64
cmake --build build --config Release --target Pollolandia_S0 Pollolandia_Headless Pollolandia_SimTest --parallel
ctest --test-dir build -C Release --output-on-failure
build\Release\Pollolandia_Headless.exe 18000
build\Release\Pollolandia_S0.exe
```

Controles: WASD/flechas, rueda zoom, Inicio centra, espacio pausa/reanuda, 1/2/4 velocidad, Esc cierra. Mapa de prueba con cuatro zonas y cuatro huellas de almacén; colores, no sprites finales. El panel mide FPS y ticks/s (ventana aproximada de un segundo), tiempo medio de ejecución del tick y atraso pendiente; Windows registra working set y memoria privada. La memoria gráfica no se mide en este incremento.

## Validación

- Compilación y pruebas del núcleo sin SDL en Linux con g++ C++20: OK.
- Dos ejecuciones headless de 18000 ticks: hash 57369db1396d7e22 en ambas.
- Compilación MSVC/SDL y prueba visual: pendientes en el PC del usuario.
- Comprobar velocidades 20/40/80 ticks/s, pausa, cámara y zoom, cierre normal.
- El hash cubre semilla, mapa y contador. No certifica todavía determinismo de unidades, economía ni lockstep.
- No incorpora entidades, pathfinding, obstáculos editables, economía, archivos de guardado ni multijugador. Los 500 habitantes y las metas de rendimiento S0 corresponden a incrementos posteriores.
- Configuración de mapa y reloj provisional en C++; JSON versionado y comandos serializables se integrarán en siguientes incrementos. No se cambia el GDD.
