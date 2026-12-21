/*
 * EP35 · Sumar sin automatizadores
 * Enunciado: Suma los enteros del 0 al 99. Calcula a mano los límites de cada hilo y combina sus resultados sin omp for ni reduction.
 *
 * Con cuatro hilos, los tramos son 0–24, 25–49, 50–74 y 75–99. Los parciales son 300, 925, 1550 y 2175. El último índice de cada tramo es inicio + elem - 1. La barrera garantiza que el hilo 0 lea los cuatro parciales ya escritos.
 */
#include <stdio.h>
#include <omp.h>


int main(void)
{
    // Preparamos el vector de datos y una posición por hilo para su suma parcial.
    const int n = 100;
    int suma = 0;
    int datos[n], parcial[4];

    // Guardamos en cada posición su índice, del 0 al 99.
    for (int i = 0; i < n; i++) {
        datos[i] = i;
    }

    // Pedimos cuatro hilos y declaramos en shared las variables que comparten.
    #pragma omp parallel num_threads(4) default(none) shared(datos, parcial, suma, n)
    {
        // Cada hilo consulta su identificador y el tamaño real del equipo.
        int id = omp_get_thread_num();
        int hilos = omp_get_num_threads();
        
        // Dividimos los datos en partes iguales y calculamos cuántos sobran.
        int elem_hilo = n / hilos;
        int resto = n % hilos;
        int elem = elem_hilo;

        // Si hay resto, el hilo 0 se encarga de los elementos sobrantes.
        if(id==0){
            elem+=resto;
        }

        // Desplazamos los demás tramos para no repetir los datos extra del hilo 0.
        int inicio = id * elem_hilo;
        if(id!=0){
            inicio+=resto;
        }

        // Cada hilo acumula su propia suma desde datos[inicio] hasta datos[inicio + elem - 1].
        int local = 0;
        for(int i = 0 ; i < elem ; i++){
            local += datos[inicio +i];
        }

        // Cada hilo escribe en su posición del vector compartido.
        parcial[id] = local;

        // Esperamos a que todos los hilos guarden sus resultados.
        #pragma omp barrier

        // Con master, solo el hilo 0 muestra los parciales y los suma.
        #pragma omp master
        {
            for (int j = 0; j < hilos; j++) {
                printf("Hilo %d = %d\n", j, parcial[j]);
                suma += parcial[j];
            }
        }
    }

    // Al terminar la región paralela, mostramos la suma total una sola vez.
    printf("Suma = %d\n", suma);
    return 0;
}
