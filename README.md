# Level 1: SPACESIM!

En esta práctica vas a **tomar el control** de una simulación gravitatoria N-cuerpos del sistema solar.

## Contexto: la misión está en tus manos

![Logo](img/logo.jpg)

Año 2027. Un misterioso glitch cuántico ha borrado del mapa a **todos** los ingenieros de [verificación y validación](https://en.wikipedia.org/wiki/Verification_and_validation) de SpaceX. El regreso de la humanidad a la superficie de la Luna — el [programa **Artemis**](https://en.wikipedia.org/wiki/Artemis_program), cuyo módulo de alunizaje es una Starship — pende de un hilo.

**Tu tarea**: analizar, corregir y optimizar la simulación numérica de la que depende la misión, y demostrar que el plan de vuelo es viable estrellando una nave de prueba contra la Luna. A propósito, claro.

¡La humanidad cuenta contigo!

## Primeros pasos – Preparación del entorno

### 1. Instala un compilador de C++

#### Windows

Instala MSYS2:

```powershell
winget install --id MSYS2.MSYS2 -e
```

Abre la terminal **MSYS2 UCRT64** (búscala en el menú Inicio) y actualiza:

```bash
pacman -Syu --noconfirm
```

Si la terminal se cierra sola, vuelve a abrirla y repite el comando anterior hasta que no queden actualizaciones. Después instala el toolchain:

```bash
pacman -S --noconfirm \
  mingw-w64-ucrt-x86_64-gcc \
  mingw-w64-ucrt-x86_64-cmake \
  mingw-w64-ucrt-x86_64-ninja
```

Por último, agrega `C:\msys64\ucrt64\bin` al `PATH` de Windows para que VS Code encuentre el compilador:

1. Menú Inicio → **Editar las variables de entorno de tu cuenta**.
2. En **Variables de usuario**, selecciona `Path` → **Editar** → **Nuevo**.
3. Pega `C:\msys64\ucrt64\bin` y acepta.

Cierra y vuelve a abrir la terminal, y verifica:

```powershell
gcc --version
cmake --version
ninja --version
```

#### Linux (Ubuntu 24.04 o posterior)

```bash
sudo apt update
sudo apt install -y cmake build-essential \
  libgl1-mesa-dev libx11-dev libxrandr-dev libxi-dev \
  libxcursor-dev libxinerama-dev libxkbcommon-dev \
  libwayland-dev wayland-protocols
```

#### macOS

* Instala [Homebrew](https://brew.sh/).
* Luego:

```bash
xcode-select --install
brew install cmake ninja
```

### 2. Instala Git

Sigue las instrucciones de <https://git-scm.com/downloads>.

### 3. Instala Visual Studio Code

* Sigue las instrucciones de <https://code.visualstudio.com/>
* Luego, desde Visual Studio Code, instala la extensión **C/C++ Extension Pack** para tener autocompletado, diagnósticos, depuración y soporte de CMake.

### 4. Compila y ejecuta

Los ingenieros glitcheados dejaron sólo este repositorio. Ábrelo en Visual Studio Code, selecciona el kit de compilación cuando CMake Tools te lo pida, y compila y ejecuta los dos targets:

* **`sim_visualizer`** — visualización 3D interactiva, útil para debugging visual.
* **`sim_headless`** — simulación sin gráficos, para mediciones rápidas.

Verás el sistema solar… quieto. **Es lo esperado**: el código de los ingenieros quedó comentado dentro de `SimulateOrbitalSimStep` ([`src/physics/solver.cpp`](src/physics/solver.cpp)), así que por ahora la simulación sólo adelanta el reloj. Ese código comentado es tu punto de partida.

### 5. Entiende el código

Parece que el glitch cuántico no sólo afectó a los ingenieros… ¡también dejó el código lleno de errores sutiles y no tan sutiles! Trata de comprenderlo para determinar qué debes corregir. Para ello la información a continuación te será muy útil.

## Physics brushup: Ley de gravitación

La **fuerza gravitatoria** que ejerce el cuerpo *j* (masa $m_j$, posición $\mathbf{r}_j$) sobre el cuerpo *i* (masa $m_i$, posición $\mathbf{r}_i$) está dada por:

$$
\mathbf{F}_{i \leftarrow j} = -G \frac{m_i m_j}{|\mathbf{r}_i - \mathbf{r}_j|^2} \, \hat{\mathbf{u}}_{j \to i}
$$

donde $\hat{\mathbf{u}}_{j \to i}$ es el **vector unitario** que apunta **desde** *j* **hacia** *i*:

$$
\hat{\mathbf{u}}_{j \to i} = \frac{\mathbf{r}_i - \mathbf{r}_j}{|\mathbf{r}_i - \mathbf{r}_j|}
$$

El signo menos indica que la fuerza es **atractiva**: apunta desde *i* hacia *j*.

La **constante de gravitación universal** vale:

$$
G = 6.67430 \times 10^{-11} \, \mathrm{m}^3 \mathrm{kg}^{-1} \mathrm{s}^{-2}
$$

La **fuerza neta** sobre el cuerpo *i* es la suma vectorial de todas las contribuciones:

$$
\mathbf{F}_i = \sum_{\substack{j=1 \\ j \neq i}}^N \mathbf{F}_{i \leftarrow j}
$$

De aquí se obtiene directamente la **aceleración** (segunda ley de Newton):

$$
\mathbf{a}_i = \frac{\mathbf{F}_i}{m_i}
$$

Para conocer cómo cambian las posiciones y velocidades con el tiempo, debemos resolver el siguiente sistema de ecuaciones diferenciales ordinarias (EDOs) de primer orden:

$$
\frac{d \mathbf{v}_i}{dt} = \mathbf{a}_i(\mathbf{r}_1, \dots, \mathbf{r}_N) \qquad \text{(ecuación del movimiento)}
$$

$$
\frac{d \mathbf{r}_i}{dt} = \mathbf{v}_i \qquad \text{(ecuación de la velocidad)}
$$

donde $i = 1, 2, \dots, N$.

En la práctica se emplean **métodos de integración numérica** para aproximar la solución de estas ecuaciones diferenciales. Estos métodos avanzan la simulación en pequeños incrementos de tiempo llamados **pasos de tiempo** (*time steps*, Δt).

Cuanto más pequeño sea el paso temporal, mayor será la precisión de la simulación, aunque también aumentará el costo computacional, ya que será necesario realizar más pasos para cubrir el mismo intervalo de tiempo.

En este repositorio, los ingenieros glitcheados utilizaron el **método de Euler**: en cada paso de tiempo, el algoritmo calcula la aceleración gravitatoria que actúa sobre cada cuerpo y luego actualiza su velocidad y su posición usando ese valor.

## Cómo está organizado el código

| Módulo | Qué hace | ¿Puedes modificarlo? |
|---|---|---|
| `physics/solver` | **El motor**: estructuras de datos, carga de efemérides e integrador N-cuerpos. No sabe que existe una misión. | **Sí.** Es lo que tienes que corregir y optimizar. |
| `physics/mission` | **El piloto y los instrumentos**: elige el paso temporal, enciende el motor, mide lo que necesites medir y decide cuándo termina la simulación. No sabe integrar. | **Sí.** Es donde escribes tu código. |
| `sim_visualizer.cpp`, `sim_headless.cpp` | Puntos de entrada | No. |
| `renderer/` | Visualización 3D | No. |
| `resources/` | Efemérides, texturas y shaders gráficos | No. |

El bucle principal de `sim_headless` es, en esencia:

```cpp
LoadMission(sim);

while (true) {
  MissionStep step = PerformMissionStep(sim);
  if (step.mission_ended) break;

  SimulateOrbitalSimStep(sim, step.time_step);
}

UnloadMission(sim);
```

Es decir: **tu código decide todo**. En cada paso, `PerformMissionStep` informa dos cosas independientes:

* `time_step`: cuánto avanza el siguiente paso. No tiene por qué ser siempre el mismo.
* `mission_ended`: si la misión ya terminó (porque cumplió sus objetivos, o porque ya no puede cumplirlos).

El orden de los cuerpos está fijado por el CSV de efemérides y el renderer depende de él:

| Índice | Cuerpo | | Índice | Cuerpo |
|---|---|---|---|---|
| 0 | Starship | | 6 | Júpiter |
| 1 | Sol | | 7 | Saturno |
| 2 | Mercurio | | 8 | Urano |
| 3 | Venus | | 9 | Neptuno |
| 4 | Tierra | | 10 | **Luna** |
| 5 | Marte | | 11+ | asteroides |

En `solver.h` tienes el enum `BodyIndex` con estos nombres: escribe `sim->bodies[kMoon]`, no `sim->bodies[10]`.

## Estado inicial de la nave

La Starship arranca en las efemérides del 16 de julio de 2027, en una **órbita de aparcamiento** alrededor de la Tierra con estos parámetros:

| Parámetro | Valor |
|---|---|
| Radio orbital (desde el centro de la Tierra) | 6871 km |
| Altitud sobre la superficie | 500 km |
| Velocidad relativa a la Tierra | 7.616 km/s (circular: $\sqrt{\mu_\oplus / r}$) |
| Período | ≈ 94 minutos |
| Plano orbital | coincidente con la eclíptica, **prógrado** |

En ese mismo instante la Luna está a **≈ 402 200 km** de la Tierra.

## La misión a rescatar

Una vez que comprendas el código, realiza las siguientes tareas:

### Corregir

**Encuentra y corrige** todos los errores (físicos, numéricos, de programación) del módulo `physics/solver`. Documenta el proceso de debugging en el archivo `ENTREGA.md`, **justificando:**

* cada error que encuentres,
* cómo lo identificaste,
* y por qué tu solución es correcta.

Usa la guía [`NO-ANDA.md`](NO-ANDA.md) y tus habilidades de debugging para entender qué está mal.

¿Y cómo sabes que ya terminaste? Cuando el sistema entero se mueva como un relojito: los planetas en sus órbitas, la Luna alrededor de la Tierra, y la Starship dando vueltas en su órbita de aparcamiento. No te conformes con mirarlo de lejos: sigue a la nave de cerca en el visualizador durante un par de órbitas completas. Si algo de lo que ves te hace ruido, confía en tu instinto — todavía queda algo por encontrar.

### Optimizar

Con el solver corregido, los planetas por fin se mueven… lento. El archivo de efemérides trae **más de 10 000 cuerpos** (la nave, el Sol, los planetas, la Luna y miles de asteroides), y entre el visualizador y las corridas de la misión vas a ejecutar millones de pasos: cada cosa que le saques al costo de un paso se multiplica por todas las veces que lo das.

* Determina la complejidad computacional y de memoria de tu algoritmo.
* Identifica y elimina los cuellos de botella computacionales y de memoria.
* Mide siempre en un build `Release` (el default del proyecto): una medición de rendimiento hecha en `Debug` no significa nada. En VS Code cambias de variante con `CMake: Select Variant`.
* Documenta todo en `ENTREGA.md`: cada optimización con su medición de antes y después.

### Verificar y validar

Recuerda el contexto: los ingenieros desaparecidos eran los de **verificación y validación**, y ese puesto ahora es tuyo. Antes de confiarle una misión a tu simulador, tienes que poder responder dos preguntas — y para cada una hay un test concreto:

**Verificar — ¿estoy calculando bien?** Repite la simulación con la mitad del Δt. Si el resultado cambia apreciablemente, tu paso era demasiado grande: achícalo hasta que la respuesta se estabilice. Es el mismo instinto que usas al testear cualquier programa: si la respuesta depende de un parámetro que no debería importar, hay un problema.

**Validar — ¿mi simulador se parece a la realidad?** La realidad te preparó el test perfecto. El **2 de agosto de 2027** — 17 días después del instante inicial de tu simulación — ocurre el [eclipse total de Sol más largo de lo que queda del siglo](https://en.wikipedia.org/wiki/Solar_eclipse_of_August_2,_2027): 6 minutos y 23 segundos de totalidad sobre Egipto, con el máximo publicado en [NASA](https://eclipse.gsfc.nasa.gov/SEsearch/SEsearchmap.php?Ecl=20270802) y [timeanddate](https://www.timeanddate.com/eclipse/solar/2027-august-2): **10:07 UTC**. Un eclipse es el Sol, la Luna y la Tierra alineados — y tu simulador simula los tres. Así que simula 18 días, con un Δt fijo y sin encender motores, y mide el momento en que el ángulo entre la dirección al Sol y la dirección a la Luna, vistas desde la Tierra, se hace mínimo. Si tu simulador predice el eclipse que millones de personas van a ver, está validado.

#### Criterios de aceptación

Estos valores están medidos con este sistema; si adoptas otro criterio, justifícalo.

| Métrica | Mínimo | Objetivo |
|---|---|---|
| Instante del máximo del eclipse | 10:07 UTC ± 10 min | ± 2 min |
| Ángulo mínimo Sol–Luna | < 0.5° | < 0.2° |
| Cambio de posición de la Luna al repetir con Δt/2 | < 100 km | < 10 km |

Nota: nuestro simulador de referencia da el máximo a las **10:06:40**, con un ángulo mínimo de **0.145°**. Nunca vas a clavar el valor publicado — el modelo simplifica la realidad — así que si estás cerca de la referencia, terminaste: no persigas el cero.

Implementa las mediciones en el módulo `physics/mission` y documenta todo en `ENTREGA.md`.

### Diseñar y simular la misión: ILT-1

Antes de arriesgar una tripulación, SpaceX exige demostrar el simulador y el plan de vuelo con una prueba integrada. Esa es tu misión: **ILT-1** (*Integrated Lunar Test 1*) — **estrellar la nave contra la Luna**. Sí, a propósito: en SpaceX a las explosiones les dicen RUD (*Rapid Unscheduled Disassembly*); la tuya será un **RSD**, *Rapid **Scheduled** Disassembly*. Así empezó la exploración lunar de verdad: Luna 2 (1959) y las sondas Ranger fueron impactos deliberados.

**Tu único control es el motor.** La nave ya está en órbita: no hay volante ni teclas de dirección — lo único que puedes decidir es **cuándo encender el motor, hacia dónde y cuán fuerte**. Y como un encendido dura minutos frente a los días que dura el viaje, se modela como un **impulso instantáneo**: aplicar un **Δv** ("delta-v") es sumarle un vector a la velocidad de la nave en un instante dado, sin tocar su posición. El Δv es *la* moneda del vuelo espacial: cada m/s cuesta combustible de forma exponencial (si quieres saber cuánto, busca la ecuación del cohete de Tsiolkovsky), por eso el encendido que abandona la órbita de aparcamiento y pone rumbo a la Luna — el **TLI** (*Trans-Lunar Injection*), de unos 3 km/s — es la maniobra cara del viaje.

Tareas:

* Implementa tu misión en el módulo `physics/mission`.
* El lanzamiento se produce a partir del **16 de julio de 2027** (el instante inicial de las efemérides). Puedes esperar en la órbita de aparcamiento el tiempo que necesites hasta encontrar la fase adecuada para el encendido.
* Calcula y aplica un TLI realista (~3.0 - 3.2 km/s) que lleve la nave hasta la Luna.
* **Objetivo: tocar la superficie de la Luna** — distancia al centro de la Luna menor que su radio, 1737.53 km.
* Puedes mover el time step según la etapa: en la órbita de aparcamiento el período es de 94 minutos, así que un paso de una hora no tiene ningún sentido, y cerca de la Luna te conviene uno mucho más chico que en el crucero — si tu paso es grande, ¡la nave puede atravesar la Luna entre un paso y el siguiente sin que lo notes! Que sea sólo aquí, eso sí: la corrida de validación del eclipse tiene que seguir con Δt fijo, o ya no estarás midiendo lo que creías.
* La detección del contacto no la tienes que programar: la trae el código de arranque. Cuando la Starship toca la Luna, el visualizador congela la simulación y anuncia **MISSION FINISHED**, y `sim_headless` termina solo. Pero ojo: ese chequeo mira la posición **una vez por paso** — el punto anterior no era decorativo.
* Antes de festejar el RSD, **verifícalo**: ¿sigue impactando con la mitad del Δt? ¿Y con el doble? Un impacto que aparece o desaparece al cambiar el paso no era un impacto: era error numérico. Tu método numérico decide si llegas a la Luna.

> **Bonus point:** los simuladores profesionales no eligen el paso a mano como acabas de hacer: estiman el error que cometen en cada paso y lo ajustan solos para mantenerlo bajo una tolerancia (busca *adaptive step size control* y *step doubling*).

Un detalle que los ingenieros glitcheados dejaron anotado antes de desaparecer: la fecha de lanzamiento no es casual. Un **16 de julio** despegó el Apollo 11 — y si encuentras la ventana natural de esta geometría, tu RSD va a caer alrededor del **20 de julio**, el aniversario del alunizaje. Eran sentimentales.

**Cómo encontrar la trayectoria — tema abierto.** Hacerlo por prueba y error con el visualizador es completamente válido, y muy divertido: prueba instantes de encendido y mira qué pasa. Pero este problema tiene 60 años de teoría hermosa detrás — la esfera de influencia, las [cónicas parcheadas](https://en.wikipedia.org/wiki/Patched_conic_approximation), el [problema restringido de tres cuerpos](https://en.wikipedia.org/wiki/Three-body_problem#Restricted_three-body_problem) — y los reportes de diseño de trayectorias del programa Apollo son públicos y sorprendentemente legibles. Hasta dónde profundizar es decisión tuya: lo que evaluamos es que documentes el camino que elegiste y lo que aprendiste en él.

Documenta en `ENTREGA.md`:

* el Δv total empleado,
* cuándo aplicas cada maniobra y **por qué** en ese momento,
* y las dificultades que encontraste y cómo las resolviste.

(Los gráficos de trayectoria son bienvenidos, pero no obligatorios.)

## Recomendaciones

* Los ingenieros glitcheados siguieron la guía de estilo [Google C++](https://google.github.io/styleguide/cppguide.html), con comentarios en formato [Doxygen](https://www.doxygen.nl/manual/docblocks.html). Hazlo tú también.
* No formatees a mano: crea un archivo `.clang-format` en la raíz del repositorio con una sola línea, `BasedOnStyle: Google`, y activa *Format on Save* en VS Code (o presiona `Shift+Alt+F`) para que se aplique solo.
* Usa **Git** y commitea de forma frecuente y con mensajes claros. Si necesitas ayuda: [Learn GitHub within GitHub](https://learn.github.com/skills)
* No modifiques los archivos `sim_visualizer.cpp`, `sim_headless.cpp` ni la carpeta `renderer/`. Todo lo que necesites controlar se controla desde `physics/`.
* No modifiques los archivos de efemérides.
* Antes de consultarnos, consulta a [Claude](https://claude.ai/), [Grok](https://grok.com/), [Gemini](https://gemini.google.com/), [ChatGPT](https://chatgpt.com/), etc. Te lo agradeceremos.

## Referencias

* Las efemérides fueron generadas con [Skyfield](https://rhodesmill.org/skyfield/), [DE440s](https://ssd.jpl.nasa.gov/planets/eph_export.html) y [MPCORB](https://www.minorplanetcenter.net/iau/MPCORB.html), en el marco eclíptico fijo J2000 y con origen en el baricentro del sistema solar.
