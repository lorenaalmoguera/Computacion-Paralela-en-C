/*
 * EP35 · Sumar sin automatizadores
 * Enunciado: Suma los enteros del 0 al 99. Calcula a mano los límites de cada hilo y combina sus resultados sin omp for ni reduction.
 *
 * Con cuatro hilos, los tramos son 0–24, 25–49, 50–74 y 75–99. Los parciales son 300, 925, 1550 y 2175. El límite superior de cada tramo queda fuera. La barrera garantiza que el hilo 0 lea los cuatro parciales ya escritos.
 *
 * main es el punto de entrada. return 0 indica que el programa ha terminado.
 * printf (stdio.h) muestra texto y sustituye cada %d por un entero.
 * omp_get_thread_num() devuelve el identificador del hilo en el equipo, desde 0.
 * omp_get_num_threads() devuelve el número real de hilos del equipo actual.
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
    const int n = 100;
    int suma = 0;
    int datos[n], parcial[4];
    for (int i = 0; i < n; i++) {
        datos[i] = i;
    }

    #pragma omp parallel num_threads(4) default(none) shared(datos, parcial, suma, n)
    {
        int id = omp_get_thread_num();
        int hilos = omp_get_num_threads();
        // Multiplicamos antes de dividir para incluir también el resto.
        int inicio = n * id / hilos;
        int fin = n * (id + 1) / hilos;
        int local = 0;
        for (int i = inicio; i < fin; i++) {
            local += datos[i];
        }
        parcial[id] = local;

        // Nadie puede leer los parciales hasta que todos los hayan guardado.
        #pragma omp barrier
        // Solo el hilo 0 recorre el vector y obtiene el total.
        #pragma omp master
        {
            for (int j = 0; j < hilos; j++) {
                printf("Hilo %d = %d\n", j, parcial[j]);
                suma += parcial[j];
            }
        }
    }
    // Al salir de parallel, el hilo 0 ya ha terminado de sumar.
    printf("Suma = %d\n", suma);
    return 0;
}
