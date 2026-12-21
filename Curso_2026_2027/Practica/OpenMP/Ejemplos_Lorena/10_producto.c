/*
 * EP35 · Producto escalar de dos formas
 * Enunciado: Para diez elementos, inicializa a[i] = i y b[i] = 2*i. Calcula el producto escalar con reduction y luego con acumulación manual. Mantén bloques de dos.
 *
 * Con cuatro hilos, el hilo 0 recibe 0, 1, 8 y 9. Aporta 0 + 2 + 128 + 162 = 292. Los demás aportan 26, 82 y 170. Ambas versiones usan el mismo reparto para aislar el efecto de la combinación.
 */
#include <stdio.h>
#include <omp.h>


int main(void)
{
    // Usamos dos acumuladores para comparar las dos formas de sumar.
    int a[10], b[10], automatico = 0, manual = 0;

    // Guardamos cada índice en a y su doble en b.
    for (int i = 0; i < 10; i++) {
        a[i] = i;
        b[i] = 2 * i;
    }

    // Primera versión. Repartimos bloques de dos índices por turnos.
    // Con reduction, OpenMP combina las sumas parciales en automatico.
    #pragma omp parallel for num_threads(4) default(none) shared(a, b) schedule(static, 2) reduction(+:automatico)
    for (int i = 0; i < 10; i++) {

        // Multiplicamos los elementos de la misma posición y acumulamos el producto.
        automatico += a[i] * b[i];
    }

    // Segunda versión. Ahora combinamos los resultados a mano.
    #pragma omp parallel num_threads(4) default(none) shared(a, b, manual)
    {
        // Cada hilo empieza su propia suma parcial en cero.
        int parcial = 0;

        // Mantenemos el reparto en bloques de dos. Con cuatro hilos, el quinto bloque vuelve al hilo 0.
        #pragma omp for schedule(static, 2)
        for (int i = 0; i < 10; i++) {
            parcial += a[i] * b[i];
        }

        // Mostramos cuánto aporta cada hilo al producto escalar.
        printf("Hilo %d = %d\n", omp_get_thread_num(), parcial);

        // Cada hilo entra una sola vez en critical para añadir su parcial al total.
        #pragma omp critical
        {
            manual += parcial;
        }
    }

    // Comprobamos que ambas versiones dan 570.
    printf("Con reduction = %d, sin reduction = %d\n", automatico, manual);
    return 0;
}
