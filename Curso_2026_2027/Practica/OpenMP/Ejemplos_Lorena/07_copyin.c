/*
 * EP35 · Copiar el valor de entrada con copyin
 * Enunciado: Repite el ejercicio 06 añadiendo copyin(fp). Comprueba de dónde sale el 15 final.
 *
 * Volvemos al ejemplo del vídeo. La global empieza en 20 y el hilo inicial la cambia a 14 antes de entrar. copyin propaga el 14. Se obtienen 15, 16, 17 y 18. Fuera continúa el hilo 0 con su 15, incluso si el hilo 3 termina el último.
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
    // copyin copia ese 14 a los demás hilos al entrar.
    #pragma omp parallel num_threads(4) default(none) copyin(fp)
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
