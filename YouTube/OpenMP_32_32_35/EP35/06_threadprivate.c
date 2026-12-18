/*
 * EP35 · Una variable global por hilo
 * Enunciado: Inicializa la global fp a 20. Antes de crear el equipo, cambia la copia del hilo inicial a 14. Dentro, suma id + 1 a cada copia.
 *
 * El hilo 0 parte de 14 y los demás de la inicialización global, 20. Los resultados por identificador son 15, 22, 23 y 24. Cada hilo escribe en su copia.
 *
 * main es el punto de entrada. return 0 indica que el programa ha terminado.
 * printf (stdio.h) muestra texto y sustituye cada %d por un entero.
 * omp_get_thread_num() devuelve el identificador del hilo en el equipo, desde 0.
 * #pragma omp introduce una directiva del compilador.
 * num_threads(4) solicita cuatro hilos. default(none) exige indicar cómo
 * se comparten los datos cuyo tratamiento no está predeterminado.
 */
#include <stdio.h>
#include <omp.h>

// threadprivate da a cada hilo su propia instancia de esta global.
int fp = 20;
#pragma omp threadprivate(fp)

// Toda la lógica del ejercicio se ejecuta en main.
int main(void)
{
    // Antes del fork solo se modifica la copia del hilo inicial.
    fp = 14;
    #pragma omp parallel num_threads(4) default(none)
    {
        int id = omp_get_thread_num();
        int antes = fp;
        fp += id + 1;
        printf("Hilo %d: %d -> %d\n", id, antes, fp);
    }
    // El hilo inicial continúa con su propia copia.
    printf("Fuera = %d\n", fp);
    return 0;
}
