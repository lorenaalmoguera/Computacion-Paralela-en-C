/*
 * EP35 · Distinguir firstprivate y lastprivate
 * Enunciado: Cada hilo empieza con base 10. Calcula base + i para i de 0 a 7 y conserva fuera el resultado de la última iteración secuencial.
 *
 * firstprivate inicializa la copia de base de cada hilo. lastprivate devuelve el valor de la iteración 7 aunque otra termine más tarde. Con bloques de dos y cuatro hilos, el hilo 3 procesa los índices 6 y 7.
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


// Toda la lógica del ejercicio se ejecuta en main.
int main(void)
{
    int base = 10, ultimo;
    // Cada hilo recibe base = 10. Se conserva el resultado del índice 7.
    #pragma omp parallel for num_threads(4) default(none) firstprivate(base) lastprivate(ultimo) schedule(static, 2)
    for (int i = 0; i < 8; i++) {
        ultimo = base + i;
        printf("Hilo %d, i = %d, valor = %d\n", omp_get_thread_num(), i, ultimo);
    }
    printf("Ultimo = %d\n", ultimo);
    return 0;
}
