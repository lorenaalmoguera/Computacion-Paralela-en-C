# TAREA 7

Se debe desarrollar un código paralelo usando MPI que procesa una imagen de tamaño n
filas x m columnas en la cual cada pixel es un unsigned char de 8 bits.

La imagen está almacenada en formato raw por filas.
La imagen filtrada ha de guardarse en el mismo formato, tarea que hará el proceso 0.

Se aplicará un filtrado de media 3x3 (es equivalente a un proceso de convolución con
matriz).

Los pixeles que no pueden filtrarse se copian de la imagen original a la filtrada.
Las imágenes pueden visualizarse con https://www.photopea.com/
