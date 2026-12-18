/*
 * EP35 · Sumar con reduction
 * Enunciado: Suma el mismo vector dejando que OpenMP reparta las iteraciones y combine los parciales.
 *
 * parallel for crea el equipo y reparte el trabajo. reduction(+:suma) crea acumuladores privados inicializados a cero y combina las aportaciones con el valor original de suma.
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

    // for distribuye las iteraciones y reduction combina los acumuladores.
    #pragma omp parallel for num_threads(4) default(none) shared(datos) reduction(+:suma)
    for (int i = 0; i < 100; i++) {
        suma += datos[i];
    }
    printf("Suma = %d\n", suma);
    return 0;
}
