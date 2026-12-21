/*
 * EP35 · Repartir un valor desde single
 * Enunciado: Haz que un único hilo asigne 100 a su variable privada y que todos reciban ese valor. Después, cada hilo suma su identificador.
 *
 * single lo ejecuta un solo hilo, que puede ser cualquiera. Al salir del bloque, copyprivate transmite su valor a las demás copias. Después cada hilo modifica la suya. Salen 100, 101, 102 y 103, en cualquier orden.
 */
#include <stdio.h>
#include <omp.h>


int main(void)
{
    int valor;

    // Pedimos cuatro hilos. Cada uno tiene su propia copia de valor, aún sin inicializar.
    #pragma omp parallel num_threads(4) default(none) private(valor)
    {
        // Cada hilo consulta su identificador para sumarlo después.
        int id = omp_get_thread_num();

        // Solo un hilo ejecuta single. Puede ser cualquiera del equipo.
        // Al terminar el bloque, copyprivate copia su valor a los demás hilos.
        // La barrera de single garantiza que todos reciban el 100 antes de continuar.
        #pragma omp single copyprivate(valor)
        {
            valor = 100;
            printf("Ejecuta single el hilo %d\n", id);
        }

        // Cada hilo suma su identificador a su copia. El hilo 2 obtiene 102.
        valor += id;
        printf("Hilo %d = %d\n", id, valor);
    }
    return 0;
}
