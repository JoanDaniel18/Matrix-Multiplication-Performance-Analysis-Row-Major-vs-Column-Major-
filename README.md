# Matrix-Multiplication-Performance-Analysis-Row-Major-vs-Column-Major-
Este proyecto evalúa y compara el rendimiento de multiplicaciones de matrices implementadas en row-major y column-major, utilizando diferentes herramientas de perfilado y análisis de rendimiento en C. Incluye mediciones con perf, pprof, cachegrind y reportes de memoria/CPU.

---

## ⚡ Objetivo

- Comparar el rendimiento de multiplicaciones de matrices en **row-major vs column-major**.
- Medir el desempeño en términos de **GFLOPS**.
- Analizar el **uso de CPU, memoria caché y heap** con distintas herramientas.
- Identificar cuellos de botella y posibles optimizaciones.

---

## 🛠️ Herramientas utilizadas

- [`perf`](https://perf.wiki.kernel.org/) – Perfilado de rendimiento.
- [`pprof`](https://github.com/google/pprof) – Visualización de perfiles de CPU.
- [`valgrind/cachegrind`](https://valgrind.org/) – Análisis de uso de caché.
- `gflops` – Métricas de rendimiento en operaciones de punto flotante.
- Heap/CPU dumps para memoria y procesamiento.

---

## 📊 Resultados destacados

- Implementaciones **row-major** mostraron mejor desempeño en la mayoría de pruebas debido a la localidad de memoria.
- **Column-major** presenta más fallos de caché, afectando los tiempos de ejecución.
- Los reportes completos se encuentran en la carpeta [`results/`](./results/).

---

## 📎 Enlace al informe

El informe con el análisis resumido de los resultados está disponible en:  
👉 [Informe PDF](./informe.pdf) *(si lo agregas después)*

---

## 📌 Cómo replicar los experimentos

```bash
# Compilar
gcc -O2 -o matmul_pt src/matmul_pt.c -lblas -lm

# Ejecutar row-major
./matmul_pt row

# Ejecutar column-major
./matmul_pt col

# Ejemplo de análisis con perf
perf stat ./matmul_pt row
perf stat ./matmul_pt col

# Ejemplo de análisis con cachegrind
valgrind --tool=cachegrind ./matmul_pt row
valgrind --tool=cachegrind ./matmul_pt col


