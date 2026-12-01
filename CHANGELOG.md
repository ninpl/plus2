# Registro de cambios

## 1.0.0 — 2026-12-01

**Estado:** versión estable preparada; la etiqueta y la release de GitHub están pendientes de publicación.

Primera versión estable de Plus2 tras la auditoría individual de las once cabeceras.

### Contenido

- `p2string.h`: cadenas dinámicas, vistas de texto, división, formato y conversiones UTF.
- `p2lista.h`: contenedor dinámico genérico con gestión explícita de objetos.
- `p2dicc.h`: diccionario ordenado por inserción con claves inmutables.
- `p2ref.h`: referencias compartidas con contador atómico.
- `p2func.h`: contenedor de funciones con borrado de tipo.
- `p2archivo.h`: lectura y escritura binaria/texto con posiciones de 64 bits.
- `p2buffer.h`: buffer circular y adaptador tipado.
- `p2tablahash.h`: tabla hash ordenada por hash con gestión de colisiones.
- `p2conj.h`: conjunto hash con valores inmutables.
- `p2ruta.h`: manipulación de rutas mediante vistas de texto.
- `p2test.h`: utilidades ligeras para pruebas unitarias.

### Correcciones de la auditoría final

- Rechazo de claves duplicadas también en los inicializadores de `p2::dicc`.
- Detección de punteros nulos a miembros de datos en `p2::func`.
- Lectura tipada de archivos transaccional: un bloque incompleto no modifica el destino.
- `readtoend` establece un tamaño de salida cero cuando el archivo está cerrado.
- Compilación independiente de las once cabeceras.

### Validación

- 660 comprobaciones automatizadas, sin fallos.
- GCC, Clang y MSVC en C++17.
- GCC con AddressSanitizer y UndefinedBehaviorSanitizer.
- Compilación aislada de las once cabeceras.
- CI sin warnings de compilación ni de configuración.

La release oficial se publicará cuando se cree la etiqueta `v1.0.0` y se configure la protección de `main`.
