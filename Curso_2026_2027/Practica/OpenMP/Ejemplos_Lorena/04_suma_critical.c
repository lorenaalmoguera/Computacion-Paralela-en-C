/*
 * EP35 · Sumar con critical
 * Enunciado: Reparte el bucle con omp for. Acumula en privado y entra una sola vez por hilo en critical.
 * Con cuatro hilos se entra cuatro veces en la región crítica. Cada hilo suma en su variable local y espera su turno solo para incorporar su resultado al total.
 */
#include <stdio.h>
#include <omp.h>


int main(void)
{
    // Preparamos el vector y ponemos la suma a cero.
    int datos[100], suma = 0;

    // Guardamos en cada posición su índice, del 0 al 99.
    for (int i = 0; i < 100; i++) {
        datos[i] = i;
    }

    // Pedimos cuatro hilos. Todos comparten el vector y la suma total.
    #pragma omp parallel num_threads(4) default(none) shared(datos, suma)
    {
        // Cada hilo tiene su propia variable local para acumular su suma parcial.
        int local = 0;

        // omp for reparte las iteraciones entre los hilos del equipo.
        // Cada hilo suma sus elementos sin modificar la suma compartida.
        #pragma omp for
        for (int i = 0; i < 100; i++) {
            local += datos[i];
        }

        // La barrera implícita de omp for espera a que todos terminen el bucle.
        // Como critical está fuera del bucle, cada hilo entra una sola vez.
        // Los hilos se turnan para añadir su parcial al total.
        #pragma omp critical
        {
            suma += local;
        }
    }

    // Al salir de parallel, la suma ya incluye todos los parciales.
    printf("Suma = %d\n", suma);
    return 0;
}
