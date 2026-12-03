# Tarea 5

Se debe desarrollar un programa paralelo usando **MPI** que procese una imagen de **n filas × m columnas**. Cada píxel es un `unsigned char` de **8 bits**.

La imagen de entrada está almacenada en **formato RAW por filas**. El **proceso 0** debe guardar la imagen filtrada en el mismo formato.

Se aplica un **filtro gaussiano horizontal de 1 × 5** con pesos `[1, 4, 6, 4, 1]`. Los píxeles que no se pueden filtrar se copian de la imagen original a la imagen filtrada.

Las imágenes se pueden visualizar en [Photopea](https://www.photopea.com/).
