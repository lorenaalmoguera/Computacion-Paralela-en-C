/*
 * EP35 · Distinguir firstprivate y lastprivate
 * Enunciado: Cada hilo empieza con base 10. Calcula base + i para i de 0 a 7 y conserva fuera el resultado de la última iteración secuencial.
 *
 * firstprivate inicializa la copia de base de cada hilo. lastprivate devuelve el valor de la iteración 7 aunque otra termine más tarde. Con bloques de dos y cuatro hilos, el hilo 3 procesa los índices 6 y 7.
 *
 */
#include <stdio.h>
#include <omp.h>


int main(void)
{
    // Partimos de 10 y guardaremos en ultimo el resultado de la última iteración.
    int base = 10, ultimo;

    // Con firstprivate, cada hilo recibe una copia de base que empieza en 10.
    // schedule(static, 2) reparte los índices por turnos en bloques de dos.
    // lastprivate conserva el resultado de i = 7, aunque otra iteración termine después.
    #pragma omp parallel for num_threads(4) default(none) firstprivate(base) lastprivate(ultimo) schedule(static, 2)
    for (int i = 0; i < 8; i++) {

        // Cada hilo calcula e imprime el resultado de la iteración que le toca.
        ultimo = base + i;
        printf("Hilo %d, i = %d, valor = %d\n", omp_get_thread_num(), i, ultimo);
    }

    // Fuera del bucle obtenemos 17 porque la última iteración calcula 10 + 7.
    printf("Ultimo = %d\n", ultimo);
    return 0;
}
