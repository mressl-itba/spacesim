# NO-ANDA

## La Épica Guía de Debugging en C++ con Visual Studio Code

¡Ey, valiente programador! ¿Tu código en C++ no funciona? ¿Sientes que estás en una batalla épica contra bugs monstruosos que acechan en las sombras de tu código? ¡No temas! Esta guía es tu brújula para salir del pozo.

## Paso 0: DON'T PANIC

Como dice esa vieja broma: **¿Qué haces si estás en un pozo? Deja de cavar.**

Tu código tiene un bug, pero el bug no se va a mover. Está ahí, agazapado en tu código, esperando que lo encuentres. Si empiezas a cambiar cosas al azar, ¡boom!: ahora tienes dos bugs.

**Consejo motivacional:** Respira hondo. Pon música épica. Cambia a modo detective.

Los novatos agregan código correctivo; los expertos eliminan el defectuoso. ¡Tú vas por experto!

## Antes de empezar: prepara el terreno

Depurar sin depurador es pelear con los ojos vendados. Dos minutos de configuración te ahorran horas:

1. **Compila en `Debug`.** El proyecto compila en `Release` por defecto (optimizado), y ahí el depurador te va a mostrar variables "optimizadas fuera" y saltos de línea raros. En VS Code: paleta de comandos (`Ctrl+Shift+P`) → **CMake: Select Variant** → `Debug`.
2. **Elige el target a depurar**: **CMake: Set Debug Target** → `sim_headless` o `sim_visualizer`.
3. **Arranca el depurador** con **CMake: Debug** (o `Ctrl+F5` para correr sin depurar). No necesitas escribir ningún `launch.json`: CMake Tools lo arma solo.

> Para los bugs numéricos de esta práctica, `sim_headless` es mucho más cómodo que `sim_visualizer`: arranca al instante, no abre ventana y puedes imprimir lo que quieras.

## Paso 1: Identifica el DÓNDE

Pregúntate: **Exactamente, ¿dónde está el problema?**

No digas "no anda". Sé preciso, como un cirujano. Clasifica tu error en una de estas categorías malvadas:

* **Error de compilación:** No compila. Mensaje críptico en la ventana de salida.
* **Crash del programa:** Compila, corre, pero explota (¡kabum!).
* **Bucle infinito:** Corre... y corre... y nunca termina.
* **Error lógico:** Corre, pero da resultados equivocados. ¡El más traicionero!

Ahora, profundiza:

* **Error de compilación:** ¿Cuál es el mensaje específico? ¿En qué línea? Enfócate sólo en el **primer** error — los siguientes suelen ser ecos del primero. En VS Code, mira el panel **Problems** (`Ctrl+Shift+M`) y haz clic en el error para saltar al código. Ojo con los errores de plantillas de C++: el mensaje es larguísimo, pero la información útil está en las primeras dos líneas.
* **Crash del programa:** ¿En qué línea? Corre con **CMake: Debug**. Cuando crashee, VS Code detiene la ejecución y te muestra el **Call Stack** en la barra lateral. Anota el tipo de error (una *access violation* / *segmentation fault* significa que tocaste memoria prohibida).
* **Bucle infinito:** Corre en modo debug y, cuando parezca colgado, presiona el botón de **pausa** (⏸) en la barra de depuración. Mira el **Call Stack** y las variables para ver dónde se atascó.
* **Error lógico:** ¿Qué función produce la salida errónea? Pon breakpoints (`F9` sobre una línea, o clic en el margen izquierdo) y avanza paso a paso con `F10` (*step over*) y `F11` (*step into*).

## Paso 2: Identifica el CUÁNDO

Ya localizaste el bug. Bien. Ahora pregúntate: **¿Qué es lo que causa el error?**

* No asumas que es "siempre". Prueba variaciones para encontrar patrones.
* ¡Reduce el input al mínimo que reproduzca el bug! En esta práctica eso es muy concreto: si algo falla con 10 000 cuerpos, prueba con **dos** (Sol y Tierra) y un solo paso de tiempo. Un problema de dos cuerpos tiene solución analítica conocida: si tu simulación no reproduce una órbita cerrada, el bug está en tu física o en tu integrador, no en los datos.

## Paso 3: Hipotetiza sobre la causa

Con el bug localizado y reproducible, ¡juega a Sherlock! Pregúntate: ¿Por qué pasa esto?

Lista hipótesis:

* ¿Off-by-one?
* ¿Puntero nulo o colgante?
* ¿Overflow, o pérdida de precisión?
* ¿Memoria no inicializada?
* ¿Un signo cambiado?

**Tip entusiasta:** ¡Sé científico! Hipótesis → Prueba → Refuta. No adivines, verifica.

## Paso 4: Prueba tu hipótesis

¡Acción! Usa el depurador para validar:

* Pon **breakpoints** en los puntos sospechosos.
* **Inspecciona variables** en el panel **Variables**, o agrega expresiones al panel **Watch** (por ejemplo `sim->bodies[4].position[0]`).
* **Breakpoints condicionales:** clic derecho sobre el breakpoint → *Edit Breakpoint* → condición (por ejemplo `i == 10`, o `std::isnan(acceleration[0])`). Son oro puro cuando el bug aparece recién en la iteración 3000.
* **Logpoints:** clic derecho en el margen → *Add Logpoint*. Imprimen un mensaje sin detener el programa y **sin recompilar**.
* **Para lógica:** imprime con `std::cout` temporales (pero quítalos después, ¡no seas perezoso!).

Si falla la hipótesis, vuelve al Paso 3. ¡Itera hasta la victoria!

## Errores comunes en C++ y cómo matarlos

* **Segmentation Fault / Access Violation:** accediste a memoria inválida. Chequea punteros y los límites de tus arrays. Truco: durante el desarrollo, usa `vector.at(i)` en lugar de `vector[i]` — `at()` lanza una excepción en vez de corromper memoria en silencio.
* **Memory leaks:** reservaste con `new`/`new[]` y no liberaste con `delete`/`delete[]`. Peor aún: mezclar `new[]` con `delete` (sin corchetes) es comportamiento indefinido. En C++ moderno la solución de fondo es no escribir `new` a mano: usa `std::vector` y deja que el destructor haga el trabajo (RAII).
* **Sanitizers, tu mejor amigo (en Linux y macOS):** recompila con detección automática de errores de memoria. Agrega en `CMakeLists.txt`, temporalmente:

  ```cmake
  add_compile_options(-fsanitize=address,undefined -g)
  add_link_options(-fsanitize=address,undefined)
  ```

  El programa aborta en el instante exacto del error y te dice exactamente dónde. En Linux también tienes `valgrind ./sim_headless`.

  **En Windows con MinGW esto no funciona**: el compilador de MSYS2 no trae AddressSanitizer. Ahí tu red de seguridad son el depurador, `vector.at(i)` y compilar con `-Wall -Wextra`.
* **Bucle infinito:** la condición nunca se hace falsa. Pausa el depurador y mira las variables del bucle.
* **Off-by-one:** `for (int i = 0; i <= n; i++)`: ¡el `<=` mata!
* **Excepciones no atrapadas:** un `std::stod` que falla lanza `std::invalid_argument` y, si nadie la atrapa, el programa termina con `terminate called after throwing...`. Peor: un `catch` vacío que se traga el error y te deja datos silenciosamente incompletos.
* **Comportamiento indefinido:** división por cero, leer variables no inicializadas, desbordar un entero con signo. Compila con `-Wall -Wextra` y **lee los warnings**: la mayoría de los bugs de esta práctica se anuncian ahí antes de morder.

## Errores numéricos: los bugs invisibles

Esta práctica es una simulación física, así que hay una familia extra de bugs que no crashea nada — simplemente te da números mal:

* **NaN e infinitos que se propagan.** Una división por cero en coma flotante no crashea: produce `inf` o `nan`, y a partir de ahí *todo* lo que lo toque se vuelve `nan`. Si tu simulación "explota" de golpe, pon un breakpoint condicional con `std::isnan(...)` y encuentra el primer instante en que aparece. Pregúntate: ¿qué distancia entre dos cuerpos podría haber dado cero?
* **Pérdida de precisión.** Un `float` tiene unos 7 dígitos decimales significativos. La órbita de Neptuno está a 4.5×10⁹ km del Sol: con 7 dígitos, el dígito menos significativo vale cientos de kilómetros. Piensa qué implica eso para tus posiciones, y qué pasa cuando **restas dos números grandes y parecidos** para obtener uno chico.
* **No compares flotantes con `==`.** Compara diferencias contra una tolerancia.
* **El orden de las operaciones importa.** `a * b / c` y `a * (b / c)` pueden dar resultados distintos, y una puede desbordar donde la otra no. Multiplicar masas de 10³⁰ kg entre sí es una forma rápida de encontrar el límite de tu tipo de datos.
* **Busca cantidades que no deberían cambiar.** Las órbitas se cierran sobre sí mismas: la distancia Tierra–Luna debe oscilar siempre entre los mismos límites (≈ 356 000 – 407 000 km), y la nave debe volver al mismo punto de su órbita de aparcamiento vuelta tras vuelta. Si algo que debería ser estable deriva con el tiempo, tienes un bug — y no necesitaste ningún dato externo para saberlo. Es la herramienta de diagnóstico más poderosa que tienes en esta práctica.

## Problemas de compilación y de CMake

* **"CMAKE_MAKE_PROGRAM is not set":** instalaste el compilador pero no un programa de build. Instala `ninja` (ver el README) y vuelve a configurar.
* **Librerías no encontradas:** en Linux, casi siempre faltan los paquetes `-dev` de X11/OpenGL que necesita raylib. Revisa la lista del README.
* **Cache stale:** cambiaste de compilador o de generador y CMake sigue usando el anterior. Paleta de comandos → **CMake: Delete Cache and Reconfigure**. Si eso no alcanza, borra la carpeta `build/` entera. (Este proyecto obtiene raylib con `FetchContent`, así que no necesitas configurar `find_package` ni `CMAKE_PREFIX_PATH` a mano.)
* **El programa no encuentra los recursos:** el mensaje típico es `error: Failed to load solar system ephemeris data file`. Los recursos se copian junto al ejecutable al compilar; si igual falla, verifica que compilaste después de tu último cambio.

## Paso 5: ¡Conviértete en depurador legendario!

* **Rubber Duck Debugging:** explica tu código a un patito de goma. ¡Magia! Encontrarás bugs solo hablando.
* **Control de versiones:** usa Git. Commitea a menudo, así puedes revertir si algo se rompe. Y si un bug apareció "de la nada", `git bisect` encuentra el commit culpable por ti.
* **Lee la documentación:** [Debugging in Visual Studio Code](https://code.visualstudio.com/docs/editor/debugging) y [cppreference](https://en.cppreference.com/).
* **Practica:** buggea código adrede y arréglalo. ¡No hay como entrenar!
* **No te rindas:** cada bug arreglado te hace 10x mejor. ¡Tú puedes!

¿Aún atascado? Te esperamos con tu bug **localizado y reproducible**, ¡los ayudantes te amarán!

Ahora, ¡vuelve a tu código y conquístalo! 🚀
