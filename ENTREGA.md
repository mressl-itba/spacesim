# SPACESIM! — Entrega

**Grupo:** X

**Integrantes:** A, B, C, D

> Esta estructura es una **guía**, no un formulario: fusiona o reordena secciones si
> tu informe queda mejor, siempre que cubras todo lo que el [README](README.md) pide
> documentar. Los textos en cursiva son indicaciones — bórralos antes de entregar.
> Regla de oro: una medición vale más que un párrafo.

---

## 1. Corrección del solver

*Una fila por error. En "cómo lo encontramos" cuenta el experimento, breakpoint o
comparación que lo reveló; en "por qué el arreglo es correcto", la evidencia.
Un error puede no ser una línea equivocada: también una decisión de diseño
puede estar mal.*

| # | Error | Cómo lo encontramos | Por qué el arreglo es correcto |
|---|---|---|---|
| 1 | | | |
| 2 | | | |

*Elige los **dos o tres errores más interesantes** y cuéntalos en detalle: qué se
observaba, qué hipótesis descartaste, cómo lo confirmaste. Preferimos profundidad
en pocos a seis renglones sobre cada uno.*

---

## 2. Optimización

*Qué cuellos de botella encontraste y con qué evidencia. Qué cambiaste, con el antes
y el después **medidos** (indica compilador, build type y cantidad de cuerpos).
Incluye qué cuerpos decidiste simular y qué le hace esa decisión a la velocidad y a
la trayectoria de la Luna.*

| Cambio | Tiempo antes | Tiempo después | ¿Afectó la precisión? |
|---|---|---|---|
| | | | |

* **Complejidad temporal:** *O(…) — justifica.*
* **Complejidad espacial:** *O(…) — justifica.*

---

## 3. Verificación y validación

*Verificación: tu integrador contra sí mismo, sin datos externos. ¿Con qué Δt fijo
te quedaste para estas corridas, y por qué?*

| Δt | Cambio de la Luna al repetir con Δt/2 [km] | Tiempo de cómputo [s] |
|---|---|---|
| | | |

*Validación: la predicción del eclipse total del 2 de agosto de 2027, tras 18 días
de simulación (ver README). Cuenta también con qué paso muestreaste el ángulo cerca
del eclipse.*

| Métrica | Mínimo | Objetivo | Obtenido |
|---|---|---|---|
| Instante del máximo del eclipse | 10:07 UTC ± 10 min | ± 2 min | |
| Ángulo mínimo Sol–Luna | < 0.5° | < 0.2° | |

---

## 4. Misión ILT-1

*Cómo encontraste la trayectoria: prueba y error, teoría, o una mezcla — cuenta el
camino. Cuándo aplicas cada maniobra y **por qué** en ese momento. Δv total. Cómo
adaptaste el time step según la etapa. Qué no salió a la primera.*

| Criterio | ¿Logrado? | ¿Verificado con Δt/2? |
|---|---|---|
| Impacto: distancia al centro de la Luna < 1737.53 km | | |

---

## 5. Conclusiones y referencias

*Qué aprendieron, qué harían distinto, qué quedó pendiente. Fuentes consultadas; si
usaste asistentes de IA, indica para qué.*
