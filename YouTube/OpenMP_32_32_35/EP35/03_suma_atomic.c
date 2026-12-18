/*
 * EP35 · Sumar con atomic
 * Enunciado: Reparte los 100 elementos con parallel for y protege cada suma mediante atomic.
 *
 * La expresión suma += datos[i] lee, suma y escribe. Dos hilos podrían leer el mismo valor y perder una actualización. atomic protege esa actualización. Se ejecuta 100 veces.
 *
 * main es el punto de entrada. return 0 indica que el programa ha terminado.
 * printf (stdio.h) muestra texto y sustituye cada %d por un entero.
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
    int datos[100], suma = 0;
    for (int i = 0; i < 100; i++) {
        datos[i] = i;
    }

    // El equipo se reparte los índices. Todos actualizan la misma suma.
    #pragma omp parallel for num_threads(4) default(none) shared(datos, suma)
    for (int i = 0; i < 100; i++) {
        // atomic protege únicamente la actualización que sigue.
        #pragma omp atomic
        suma += datos[i];
    }
    printf("Suma = %d\n", suma);
    return 0;
}
