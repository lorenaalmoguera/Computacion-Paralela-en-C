/*
 * EP35 · Sumar con critical
 * Enunciado: Reparte el bucle con omp for. Acumula en privado y entra una sola vez por hilo en critical.
 *
 * Con cuatro hilos se entra cuatro veces en la región crítica. Cada hilo suma en su variable local y espera su turno solo para incorporar su resultado al total.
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

    #pragma omp parallel num_threads(4) default(none) shared(datos, suma)
    {
        // Al declararse dentro de parallel, local pertenece a cada hilo.
        int local = 0;
        // for reutiliza el equipo y distribuye las iteraciones.
        #pragma omp for
        for (int i = 0; i < 100; i++) {
            local += datos[i];
        }
        // Solo un hilo a la vez incorpora su parcial a la suma común.
        #pragma omp critical
        {
            suma += local;
        }
    }
    printf("Suma = %d\n", suma);
    return 0;
}
