/*
 * EP35 · Producto escalar de dos formas
 * Enunciado: Para diez elementos, inicializa a[i] = i y b[i] = 2*i. Calcula el producto escalar con reduction y luego con acumulación manual. Mantén bloques de dos.
 *
 * Con cuatro hilos, el hilo 0 recibe 0, 1, 8 y 9. Aporta 0 + 2 + 128 + 162 = 292. Los demás aportan 26, 82 y 170. Ambas versiones usan el mismo reparto para aislar el efecto de la combinación.
 *
 * main es el punto de entrada. return 0 indica que el programa ha terminado.
 * printf (stdio.h) muestra texto y sustituye cada %d por un entero.
 * omp_get_thread_num() devuelve el identificador del hilo en el equipo, desde 0.
 * #pragma omp introduce una directiva del compilador.
 * num_threads(4) solicita cuatro hilos. default(none) exige indicar cómo
 * se comparten los datos cuyo tratamiento no está predeterminado.
 * shared permite que los hilos accedan al mismo objeto.
 */
#include <stdio.h>
#include <omp.h>


// Toda la lógica del ejercicio se ejecuta en main.
int main(void)
{
    int a[10], b[10], automatico = 0, manual = 0;
    for (int i = 0; i < 10; i++) {
        a[i] = i;
        b[i] = 2 * i;
    }

    // Los bloques de dos se asignan por turnos. OpenMP combina las sumas.
    #pragma omp parallel for num_threads(4) default(none) shared(a, b) schedule(static, 2) reduction(+:automatico)
    for (int i = 0; i < 10; i++) {
        automatico += a[i] * b[i];
    }

    #pragma omp parallel num_threads(4) default(none) shared(a, b, manual)
    {
        int parcial = 0;
        // El reparto es idéntico. Cada hilo mantiene su propio acumulador.
        #pragma omp for schedule(static, 2)
        for (int i = 0; i < 10; i++) {
            parcial += a[i] * b[i];
        }
        printf("Hilo %d = %d\n", omp_get_thread_num(), parcial);
        // Se protege una incorporación por hilo, fuera del bucle.
        #pragma omp critical
        {
            manual += parcial;
        }
    }
    printf("Con reduction = %d, sin reduction = %d\n", automatico, manual);
    return 0;
}
