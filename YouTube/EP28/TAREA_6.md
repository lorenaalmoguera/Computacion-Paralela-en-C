# Tarea 6

Se debe desarrollar un programa paralelo usando **MPI** que procese una imagen de **n filas × m columnas**. Cada píxel es un `unsigned char` de **8 bits**.

La imagen de entrada está almacenada en **formato RAW por filas**. El **proceso 0** debe guardar la imagen filtrada en el mismo formato.

Se aplica un **filtro gaussiano horizontal de 1 × 5** con pesos `[1, 4, 6, 4, 1]`. Se filtran **todos los píxeles** aplicando una **extensión simétrica**.

La extensión simétrica se realiza en memoria de dos formas:

1. El **proceso 0** extiende toda la imagen y después la distribuye.
2. **Cada proceso** realiza la extensión sobre el bloque de filas que procesa.

Las imágenes se pueden visualizar en [Photopea](https://www.photopea.com/).
