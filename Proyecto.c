#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#define MAX_ESTACIONES 400
#define MAX_NOMBRE 100
#define MAX_LINEA 256

/* =========================================================================
   ESTRUCTURAS DE DATOS
   ========================================================================= */

typedef struct {
    int numero;
    char nombre[MAX_NOMBRE];
    int tipo_parada; // 1 = Regular, 2 = Transferencia (solo activo en Caracas)
} Estacion;

typedef struct {
    char nombre_metro[MAX_NOMBRE];
    int num_estaciones;
    int es_caracas; // 1 si el mapa es de Caracas, 0 en caso contrario
    Estacion estaciones[MAX_ESTACIONES + 1];
    int conexiones[MAX_ESTACIONES + 1][MAX_ESTACIONES + 1];
} MapaMetro;

typedef struct {
    int estacion;
    int costo;
    int anterior;
} TernaRuta;

/* =========================================================================
   PROTOTIPOS DE FUNCIONES
   ========================================================================= */
// Nivel 1: Entrada/Salida, Archivos y Utilidades
void inicializarMapa(MapaMetro *mapa);
void limpiarSaltoLinea(char *cadena);
void detectarModoCaracas(MapaMetro *mapa);
int calcularPermutacion(int n, int r);
void cargarMapaTeclado(MapaMetro *mapa);
int cargarMapaArchivo(MapaMetro *mapa, const char *nombreArchivo);
void exportarTodasLasRutas(const MapaMetro *mapa, const char *nombreArchivo);

// Nivel 2: Algoritmo de Rutas Mas Cortas
int buscarIndicePorEstacion(const TernaRuta lista[], int cantidad, int estacion);
void eliminarDeLista(TernaRuta lista[], int *cantidad, int indice);
void rutinaEliminacion(TernaRuta nuevasRutas[], int cantNuevas,
                       TernaRuta abiertos[], int *cantAbiertos,
                       TernaRuta cerrados[], int *cantCerrados);
void calcularRutas(const MapaMetro *mapa, int origen, int destino,
                   TernaRuta cerrados[], int *cantCerrados);
int reconstruirCamino(const TernaRuta cerrados[], int cantCerrados,
                      int origen, int destino, int camino[]);

// Nivel 3: Visualizacion, Tiempos, Voz Neuronal y Menus
void hablarTexto(const char *texto, int vozActiva);
void mostrarEstaciones(const MapaMetro *mapa);
void mostrarConexionesDirectas(const MapaMetro *mapa, int numEstacion);
void listarRutasMaxN(const MapaMetro *mapa, int origen, int maxN);
int calcularTiempoCaracas(const MapaMetro *mapa, const int camino[], int longitud);
void mostrarRutaEntreDos(const MapaMetro *mapa, const char *nombreUsuario,
                         int origen, int destino, int vozActiva);
void menuOperaciones(MapaMetro *mapa, const char *nombreUsuario, int *vozActiva);

/* =========================================================================
   FUNCIÓN PRINCIPAL (NIVEL 0)
   ========================================================================= */
int main() {
    MapaMetro mapa;
    int opcion;
    int vozActiva = 0;
    char buffer[MAX_LINEA];
    char nombreUsuario[MAX_NOMBRE];
    char nombreArchivo[MAX_NOMBRE];

    printf("====================================================\n");
    printf("      SISTEMA DE GESTION DE RECORRIDOS DE METRO     \n");
    printf("====================================================\n");
    printf("Por favor, ingrese su nombre: ");
    if (fgets(nombreUsuario, MAX_NOMBRE, stdin) != NULL) {
        limpiarSaltoLinea(nombreUsuario);
    }
    if (strlen(nombreUsuario) == 0) {
        strcpy(nombreUsuario, "Usuario");
    }

    printf("Desea activar el asistente de voz? (1 = Si, 0 = No): ");
    if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
        int resp = 0;
        if (sscanf(buffer, "%d", &resp) == 1 && resp == 1) {
            vozActiva = 1;
        }
    }

    printf("\nBienvenido(a), %s. [Asistente de voz: %s]\n",
           nombreUsuario, vozActiva ? "ACTIVADO" : "DESACTIVADO");

    if (vozActiva) {
        char saludo[256];
        snprintf(saludo, sizeof(saludo),
                 "Bienvenido %s. Sistema de gestion de recorridos de metro iniciado.",
                 nombreUsuario);
        hablarTexto(saludo, vozActiva);
    }

    do {
        printf("\n====================================================\n");
        printf("  MENU PRINCIPAL | Usuario: %s\n", nombreUsuario);
        printf("====================================================\n");
        printf("  1) Introducir un mapa por teclado\n");
        printf("  2) Cargar un mapa desde un archivo\n");
        printf("  3) Salir del programa\n");
        printf("----------------------------------------------------\n");
        printf("Seleccione una opcion: ");

        opcion = 0;
        if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
            sscanf(buffer, "%d", &opcion);
        }

        switch (opcion) {
            case 1:
                cargarMapaTeclado(&mapa);
                menuOperaciones(&mapa, nombreUsuario, &vozActiva);
                break;

            case 2:
                printf("\nIngrese el nombre del archivo (ej. Caracas.txt, Bogota.txt, Valencia.txt): ");
                if (fgets(nombreArchivo, MAX_NOMBRE, stdin) != NULL) {
                    limpiarSaltoLinea(nombreArchivo);
                }

                if (cargarMapaArchivo(&mapa, nombreArchivo)) {
                    printf("\n[OK] Mapa '%s' cargado con exito (%d estaciones).\n",
                           mapa.nombre_metro, mapa.num_estaciones);
                    if (mapa.es_caracas) {
                        printf("[INFO] Modo Caracas activado: Calculo de tiempo estimado (4 min/tramo) disponible.\n");
                    }
                    if (vozActiva) {
                        char avisoCarga[256];
                        snprintf(avisoCarga, sizeof(avisoCarga),
                                 "Mapa %s cargado con exito, con %d estaciones.",
                                 mapa.nombre_metro, mapa.num_estaciones);
                        hablarTexto(avisoCarga, vozActiva);
                    }
                    menuOperaciones(&mapa, nombreUsuario, &vozActiva);
                }
                break;

            case 3:
                printf("\nHasta luego, %s! Cerrando el sistema.\n", nombreUsuario);
                if (vozActiva) {
                    char despedida[200];
                    snprintf(despedida, sizeof(despedida), "Hasta luego %s. Cerrando el sistema.", nombreUsuario);
                    hablarTexto(despedida, vozActiva);
                }
                break;

            default:
                printf("\n[ERROR] Opcion invalida. Intente de nuevo.\n");
        }
    } while (opcion != 3);

    return 0;
}

/* =========================================================================
   IMPLEMENTACIÓN DE FUNCIONES - NIVEL 1 (ENTRADA, SALIDA Y ARCHIVOS)
   ========================================================================= */

/**
 * Inicializa todos los campos del registro MapaMetro y limpia la matriz
 * de conexiones en 0 para permitir cargar distintos mapas en una misma sesion.
 */
void inicializarMapa(MapaMetro *mapa) {
    strcpy(mapa->nombre_metro, "");
    mapa->num_estaciones = 0;
    mapa->es_caracas = 0;

    for (int i = 0; i <= MAX_ESTACIONES; i++) {
        mapa->estaciones[i].numero = 0;
        strcpy(mapa->estaciones[i].nombre, "");
        mapa->estaciones[i].tipo_parada = 1;
        for (int j = 0; j <= MAX_ESTACIONES; j++) {
            mapa->conexiones[i][j] = 0;
        }
    }
}

/**
 * Elimina los caracteres de salto de linea ('\n' o '\r') al final de una cadena.
 */
void limpiarSaltoLinea(char *cadena) {
    int len = strlen(cadena);
    while (len > 0 && (cadena[len - 1] == '\n' || cadena[len - 1] == '\r')) {
        cadena[len - 1] = '\0';
        len--;
    }
}

/**
 * Detecta si el nombre del sistema de metro corresponde a Caracas
 * (sin importar mayusculas o minusculas) para activar el calculo de tiempos.
 */
void detectarModoCaracas(MapaMetro *mapa) {
    char copia[MAX_NOMBRE];
    int i;
    for (i = 0; mapa->nombre_metro[i] != '\0' && i < MAX_NOMBRE - 1; i++) {
        copia[i] = toupper((unsigned char)mapa->nombre_metro[i]);
    }
    copia[i] = '\0';

    if (strstr(copia, "CARACAS") != NULL) {
        mapa->es_caracas = 1;
    } else {
        mapa->es_caracas = 0;
    }
}

/**
 * Calcula la permutacion sin repeticion P(n, r) = n! / (n - r)!
 * Para r = 2 devuelve el maximo de conexiones dirigidas distintas posibles
 * entre n estaciones (pares ordenados origen -> destino sin bucles).
 */
int calcularPermutacion(int n, int r) {
    if (r < 0 || r > n) return 0;
    int resultado = 1;
    for (int i = 0; i < r; i++) {
        resultado *= (n - i);
    }
    return resultado;
}

/**
 * Opcion 1 del Menu Principal: Permite al usuario introducir manualmente
 * el nombre del sistema de metro, sus estaciones y sus conexiones.
 * Acota el maximo de conexiones mediante la permutacion P(N, 2), valida duplicados,
 * utiliza lectura segura con fgets y ofrece un menu explicito para terminar antes.
 */
void cargarMapaTeclado(MapaMetro *mapa) {
    char buffer[MAX_LINEA];
    inicializarMapa(mapa);

    printf("\n--- CREACION MANUAL DE MAPA DE METRO ---\n");
    printf("Ingrese el nombre del sistema de metro: ");
    if (fgets(mapa->nombre_metro, MAX_NOMBRE, stdin) != NULL) {
        limpiarSaltoLinea(mapa->nombre_metro);
    }
    if (strlen(mapa->nombre_metro) == 0) {
        strcpy(mapa->nombre_metro, "METRO SIN NOMBRE");
    }
    detectarModoCaracas(mapa);

    while (1) {
        printf("Ingrese el numero de estaciones (2 a %d): ", MAX_ESTACIONES);
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) return;
        if (sscanf(buffer, "%d", &mapa->num_estaciones) == 1 &&
            mapa->num_estaciones >= 2 && mapa->num_estaciones <= MAX_ESTACIONES) {
            break;
        }
        printf("[ERROR] Ingrese un numero entero valido entre 2 y %d.\n", MAX_ESTACIONES);
    }

    printf("\n--- INGRESO DE ESTACIONES ---\n");
    for (int i = 1; i <= mapa->num_estaciones; i++) {
        mapa->estaciones[i].numero = i;
        printf("Nombre de la estacion %d: ", i);
        if (fgets(mapa->estaciones[i].nombre, MAX_NOMBRE, stdin) != NULL) {
            limpiarSaltoLinea(mapa->estaciones[i].nombre);
        }
        if (strlen(mapa->estaciones[i].nombre) == 0) {
            snprintf(mapa->estaciones[i].nombre, MAX_NOMBRE, "Estacion %d", i);
        }

        if (mapa->es_caracas) {
            printf("  Tipo de parada para '%s' (1 = Regular, 2 = Transferencia) [Enter = Regular]: ",
                   mapa->estaciones[i].nombre);
            if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
                int tipo = 1;
                if (sscanf(buffer, "%d", &tipo) == 1 && (tipo == 1 || tipo == 2)) {
                    mapa->estaciones[i].tipo_parada = tipo;
                }
            }
        }
    }

    int maxConexiones = calcularPermutacion(mapa->num_estaciones, 2);
    int conexionesRegistradas = 0;

    printf("\n--- INGRESO DE CONEXIONES DIRECTAS ---\n");
    printf("Maximo de combinaciones posibles P(%d, 2): %d\n",
           mapa->num_estaciones, maxConexiones);

    while (conexionesRegistradas < maxConexiones) {
        int opcionSub = 0;
        printf("\n----------------------------------------------------\n");
        printf("  Conexiones registradas: %d de %d\n", conexionesRegistradas, maxConexiones);
        printf("  1) Agregar una conexion directa\n");
        printf("  2) Terminar carga de conexiones y continuar\n");
        printf("----------------------------------------------------\n");
        printf("Seleccione una opcion: ");

        if (fgets(buffer, sizeof(buffer), stdin) == NULL) break;
        if (sscanf(buffer, "%d", &opcionSub) != 1 || (opcionSub != 1 && opcionSub != 2)) {
            printf("[ERROR] Opcion invalida. Ingrese 1 para agregar o 2 para terminar.\n");
            continue;
        }

        if (opcionSub == 2) {
            printf("\n[INFO] Carga de conexiones finalizada por el usuario.\n");
            break;
        }

        int orig, dest;
        printf("Ingrese estacion origen y destino (ej: 1 2): ");
        if (fgets(buffer, sizeof(buffer), stdin) == NULL) break;

        if (sscanf(buffer, "%d %d", &orig, &dest) != 2) {
            printf("  [ERROR] Formato invalido. Debe ingresar dos numeros separados por espacio.\n");
            continue;
        }

        if (orig < 1 || orig > mapa->num_estaciones || dest < 1 || dest > mapa->num_estaciones) {
            printf("  [ERROR] Estaciones fuera de rango (1 a %d).\n", mapa->num_estaciones);
        } else if (orig == dest) {
            printf("  [ERROR] Una estacion no puede conectarse consigo misma.\n");
        } else if (mapa->conexiones[orig][dest] == 1) {
            printf("  [AVISO] La conexion %s -> %s ya estaba registrada.\n",
                   mapa->estaciones[orig].nombre, mapa->estaciones[dest].nombre);
        } else {
            mapa->conexiones[orig][dest] = 1;
            conexionesRegistradas++;
            printf("  [OK] Conexion %s -> %s registrada (%d/%d).\n",
                   mapa->estaciones[orig].nombre, mapa->estaciones[dest].nombre,
                   conexionesRegistradas, maxConexiones);
        }
    }

    if (conexionesRegistradas == maxConexiones) {
        printf("\n[INFO] Se alcanzo el limite maximo de combinaciones posibles P(%d, 2) = %d.\n",
               mapa->num_estaciones, maxConexiones);
    }
    printf("[OK] Mapa creado exitosamente con %d conexiones.\n", conexionesRegistradas);
}

/**
 * Opcion 2 del Menu Principal: Lee un mapa desde un archivo de texto.
 * Si no encuentra el archivo en la carpeta actual, busca un nivel arriba (../)
 * para soportar la ejecucion desde subcarpetas como 'output/'.
 */
int cargarMapaArchivo(MapaMetro *mapa, const char *nombreArchivo) {
    FILE *archivo = fopen(nombreArchivo, "r");

    if (archivo == NULL) {
        char rutaAlternativa[MAX_LINEA];
        snprintf(rutaAlternativa, sizeof(rutaAlternativa), "../%s", nombreArchivo);
        archivo = fopen(rutaAlternativa, "r");
    }

    if (archivo == NULL) {
        printf("\n[ERROR] No se pudo abrir el archivo '%s'. Verifique que exista.\n", nombreArchivo);
        return 0;
    }

    inicializarMapa(mapa);
    char linea[MAX_LINEA];
    int estadoLectura = 0; // 0 = cabecera, 1 = estaciones, 2 = conexiones

    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        limpiarSaltoLinea(linea);
        if (strlen(linea) == 0) continue;

        if (strncmp(linea, "nombre del metro:", 17) == 0) {
            char *inicioNombre = linea + 17;
            while (*inicioNombre == ' ') inicioNombre++;
            strcpy(mapa->nombre_metro, inicioNombre);
            detectarModoCaracas(mapa);
        } 
        else if (strncmp(linea, "numero de estaciones:", 21) == 0) {
            sscanf(linea + 21, "%d", &mapa->num_estaciones);
            estadoLectura = 1;
        } 
        else if (strcmp(linea, "estaciones:") == 0) {
            estadoLectura = 1;
        } 
        else if (strcmp(linea, "conexiones:") == 0) {
            estadoLectura = 2;
        } 
        else if (estadoLectura == 1) {
            int num;
            char nombreEst[MAX_NOMBRE];
            if (sscanf(linea, " %d %[^\n]", &num, nombreEst) == 2) {
                if (num >= 1 && num <= mapa->num_estaciones && num <= MAX_ESTACIONES) {
                    mapa->estaciones[num].numero = num;
                    strcpy(mapa->estaciones[num].nombre, nombreEst);
                    
                    if (mapa->es_caracas && (strstr(nombreEst, "PLAZA VENEZUELA") != NULL ||
                        strstr(nombreEst, "CAPUCHINOS") != NULL)) {
                        mapa->estaciones[num].tipo_parada = 2;
                    }
                }
            }
        } 
        else if (estadoLectura == 2) {
            int origen, destino;
            if (sscanf(linea, " %d %d", &origen, &destino) == 2) {
                if (origen >= 1 && origen <= mapa->num_estaciones &&
                    destino >= 1 && destino <= mapa->num_estaciones) {
                    mapa->conexiones[origen][destino] = 1;
                }
            }
        }
    }

    fclose(archivo);
    return 1;
}

/**
 * Opcion 5 del Submenu: Crea el archivo de salida de la Seccion 3 del enunciado,
 * conteniendo el mapa y las rutas mas cortas para cada par de estaciones.
 */
void exportarTodasLasRutas(const MapaMetro *mapa, const char *nombreArchivo) {
    FILE *salida = fopen(nombreArchivo, "w");
    if (salida == NULL) {
        printf("\n[ERROR] No se pudo crear el archivo '%s'.\n", nombreArchivo);
        return;
    }

    fprintf(salida, "nombre del metro: %s\n", mapa->nombre_metro);
    fprintf(salida, "numero de estaciones: %d\n", mapa->num_estaciones);
    fprintf(salida, "estaciones:\n");
    for (int i = 1; i <= mapa->num_estaciones; i++) {
        fprintf(salida, "%d %s\n", mapa->estaciones[i].numero, mapa->estaciones[i].nombre);
    }

    fprintf(salida, "conexiones:\n");
    for (int i = 1; i <= mapa->num_estaciones; i++) {
        for (int j = 1; j <= mapa->num_estaciones; j++) {
            if (mapa->conexiones[i][j] == 1) {
                fprintf(salida, "%d %d\n", i, j);
            }
        }
    }

    fprintf(salida, "rutas mas cortas:\n");
    for (int origen = 1; origen <= mapa->num_estaciones; origen++) {
        TernaRuta cerrados[MAX_ESTACIONES + 1];
        int cantCerrados = 0;
        calcularRutas(mapa, origen, -1, cerrados, &cantCerrados);

        for (int destino = 1; destino <= mapa->num_estaciones; destino++) {
            if (origen == destino) continue;
            int camino[MAX_ESTACIONES + 1];
            int len = reconstruirCamino(cerrados, cantCerrados, origen, destino, camino);
            if (len > 0) {
                fprintf(salida, "<");
                for (int k = 0; k < len; k++) {
                    fprintf(salida, "%d%s", camino[k], (k < len - 1) ? "," : "");
                }
                fprintf(salida, ">\n");
            }
        }
    }

    fclose(salida);
    printf("\n[OK] Archivo '%s' generado exitosamente.\n", nombreArchivo);
}

/* =========================================================================
   IMPLEMENTACIÓN DE FUNCIONES - NIVEL 2 (ALGORITMO DEL ENUNCIADO)
   ========================================================================= */

/**
 * Busca la posicion de una estacion terminal dentro de una lista de ternas.
 * Retorna su indice o -1 si no se encuentra.
 */
int buscarIndicePorEstacion(const TernaRuta lista[], int cantidad, int estacion) {
    for (int i = 0; i < cantidad; i++) {
        if (lista[i].estacion == estacion) {
            return i;
        }
    }
    return -1;
}

/**
 * Elimina la terna ubicada en 'indice' desplazando los elementos posteriores.
 */
void eliminarDeLista(TernaRuta lista[], int *cantidad, int indice) {
    if (indice < 0 || indice >= *cantidad) return;
    for (int i = indice; i < (*cantidad) - 1; i++) {
        lista[i] = lista[i + 1];
    }
    (*cantidad)--;
}

/**
 * Rutina de eliminacion (Paso 1.5 del enunciado):
 * Evalua cada nueva ruta generada P^i frente a las listas de abiertos y cerrados.
 */
void rutinaEliminacion(TernaRuta nuevasRutas[], int cantNuevas,
                       TernaRuta abiertos[], int *cantAbiertos,
                       TernaRuta cerrados[], int *cantCerrados) {
    for (int i = 0; i < cantNuevas; i++) {
        TernaRuta pi = nuevasRutas[i];
        int idxAbierto = buscarIndicePorEstacion(abiertos, *cantAbiertos, pi.estacion);
        int idxCerrado = buscarIndicePorEstacion(cerrados, *cantCerrados, pi.estacion);

        if (idxAbierto != -1) {
            if (pi.costo < abiertos[idxAbierto].costo) {
                eliminarDeLista(abiertos, cantAbiertos, idxAbierto);
                abiertos[*cantAbiertos] = pi;
                (*cantAbiertos)++;
            }
        } else if (idxCerrado != -1) {
            if (pi.costo < cerrados[idxCerrado].costo) {
                eliminarDeLista(cerrados, cantCerrados, idxCerrado);
                abiertos[*cantAbiertos] = pi;
                (*cantAbiertos)++;
            }
        } else {
            abiertos[*cantAbiertos] = pi;
            (*cantAbiertos)++;
        }
    }
}

/**
 * Algoritmo de busqueda de la ruta mas corta (Seccion 2 del enunciado).
 * - Si destino == -1: calcula todas las rutas mas cortas desde 'origen'.
 * - Si destino > 0  : se detiene apenas cierra la ruta hacia 'destino'.
 */
void calcularRutas(const MapaMetro *mapa, int origen, int destino,
                   TernaRuta cerrados[], int *cantCerrados) {
    TernaRuta abiertos[MAX_ESTACIONES + 1];
    int cantAbiertos = 0;
    *cantCerrados = 0;

    // (0) Abrir la ruta inicial P_0 = (S, 0, *)
    abiertos[0].estacion = origen;
    abiertos[0].costo = 0;
    abiertos[0].anterior = 0;
    cantAbiertos = 1;

    // (1) Mientras existan rutas abiertas
    while (cantAbiertos > 0) {
        // (1.1) Escoger la ruta abierta con menor numero de conexiones c_j
        int idxMin = 0;
        for (int i = 1; i < cantAbiertos; i++) {
            if (abiertos[i].costo < abiertos[idxMin].costo) {
                idxMin = i;
            }
        }
        TernaRuta pj = abiertos[idxMin];

        // (1.2) Cerrar P_j
        eliminarDeLista(abiertos, &cantAbiertos, idxMin);
        cerrados[*cantCerrados] = pj;
        (*cantCerrados)++;

        // Parada temprana si solo se busca la ruta hacia una estacion destino T
        if (destino != -1 && pj.estacion == destino) {
            break;
        }

        // (1.3) y (1.4) Obtener estaciones adyacentes e^i y construir ternas P^i
        TernaRuta nuevasRutas[MAX_ESTACIONES + 1];
        int cantNuevas = 0;

        for (int ei = 1; ei <= mapa->num_estaciones; ei++) {
            if (mapa->conexiones[pj.estacion][ei] == 1) {
                nuevasRutas[cantNuevas].estacion = ei;
                nuevasRutas[cantNuevas].costo = pj.costo + 1;
                nuevasRutas[cantNuevas].anterior = pj.estacion;
                cantNuevas++;
            }
        }

        // (1.5) Ejecutar rutina de eliminacion
        rutinaEliminacion(nuevasRutas, cantNuevas, abiertos, &cantAbiertos, cerrados, cantCerrados);
    }
}

/**
 * Reconstruye la secuencia de estaciones <S, ..., T> siguiendo las ternas cerradas
 * de forma inversa y luego invirtiendo el arreglo resultante.
 * Retorna la longitud del camino, o 0 si no existe ruta posible.
 */
int reconstruirCamino(const TernaRuta cerrados[], int cantCerrados,
                      int origen, int destino, int camino[]) {
    int inverso[MAX_ESTACIONES + 1];
    int pasos = 0;
    int actual = destino;

    while (actual != 0) {
        int idx = buscarIndicePorEstacion(cerrados, cantCerrados, actual);
        if (idx == -1) return 0;

        inverso[pasos++] = actual;
        if (actual == origen) break;
        actual = cerrados[idx].anterior;
    }

    for (int i = 0; i < pasos; i++) {
        camino[i] = inverso[pasos - 1 - i];
    }
    return pasos;
}

/* =========================================================================
   IMPLEMENTACIÓN DE FUNCIONES - NIVEL 3 (VISUALIZACIÓN, VOZ NEURONAL Y MENÚS)
   ========================================================================= */

/**
 * Reproduce un mensaje por voz neuronal natural en espanol (edge-tts)
 * usando la voz 'es-VE-SebastianNeural' y lo reproduce con Windows Media.
 * Si no hay conexion a internet o no esta instalado edge-tts, usa
 * automaticamente el sintetizador nativo de Windows como respaldo.
 */
void hablarTexto(const char *texto, int vozActiva) {
    if (!vozActiva || texto == NULL || strlen(texto) == 0) return;

    char textoLimpio[512];
    int j = 0;
    for (int i = 0; texto[i] != '\0' && j < (int)sizeof(textoLimpio) - 1; i++) {
        if (texto[i] != '\'' && texto[i] != '\"') {
            textoLimpio[j++] = texto[i];
        }
    }
    textoLimpio[j] = '\0';

    // 1. Generar audio MP3 con voz neuronal natural en espanol (Venezuela)
    char cmdGenerar[1024];
    snprintf(cmdGenerar, sizeof(cmdGenerar),
             "edge-tts --voice es-VE-SebastianNeural --text \"%s\" --write-media temp_voz.mp3 >nul 2>&1",
             textoLimpio);

    int estado = system(cmdGenerar);

    // 2. Si edge-tts genero el archivo correctamente, reproducirlo en segundo plano oculto
    if (estado == 0) {
        const char *cmdReproducir =
            "powershell -WindowStyle Hidden -Command \""
            "Add-Type -AssemblyName presentationCore; "
            "$p = New-Object System.Windows.Media.MediaPlayer; "
            "$p.Open([uri](Resolve-Path 'temp_voz.mp3').Path); "
            "$p.Play(); "
            "Start-Sleep -Milliseconds 600; "
            "while ($p.Position -lt $p.NaturalDuration.TimeSpan) { Start-Sleep -Milliseconds 150 }; "
            "$p.Close();\"";
        system(cmdReproducir);
        remove("temp_voz.mp3");
    } else {
        // 3. Respaldo automatico sin internet (SAPI nativo de Windows en espanol)
        char cmdRespaldo[1200];
        snprintf(cmdRespaldo, sizeof(cmdRespaldo),
                 "powershell -WindowStyle Hidden -Command \""
                 "Add-Type -AssemblyName System.Speech; "
                 "$s = New-Object System.Speech.Synthesis.SpeechSynthesizer; "
                 "$v = $s.GetInstalledVoices() | Where-Object { $_.VoiceInfo.Culture.Name -like 'es*' } | Select-Object -First 1; "
                 "if ($v) { $s.SelectVoice($v.VoiceInfo.Name) }; "
                 "$s.Speak('%s');\"",
                 textoLimpio);
        system(cmdRespaldo);
    }
}

/**
 * Opcion 1 del Submenu: Imprime por pantalla el nombre del mapa del metro
 * y todas sus estaciones (numero y nombre).
 */
void mostrarEstaciones(const MapaMetro *mapa) {
    printf("\n====================================================\n");
    printf("  MAPA: %s\n", mapa->nombre_metro);
    printf("====================================================\n");
    for (int i = 1; i <= mapa->num_estaciones; i++) {
        printf("  %2d %s", mapa->estaciones[i].numero, mapa->estaciones[i].nombre);
        if (mapa->es_caracas && mapa->estaciones[i].tipo_parada == 2) {
            printf(" [Transferencia]");
        }
        printf("\n");
    }
    printf("====================================================\n");
}

/**
 * Opcion 2 del Submenu: Lista todas las conexiones directas (sus nombres)
 * desde una estacion solicitada al usuario (su numero).
 */
void mostrarConexionesDirectas(const MapaMetro *mapa, int numEstacion) {
    if (numEstacion < 1 || numEstacion > mapa->num_estaciones) {
        printf("\n[ERROR] Numero de estacion invalido.\n");
        return;
    }

    printf("\nConexiones directas desde %s (%d):\n",
           mapa->estaciones[numEstacion].nombre, numEstacion);
    int contador = 0;
    for (int j = 1; j <= mapa->num_estaciones; j++) {
        if (mapa->conexiones[numEstacion][j] == 1) {
            printf("  - %s\n", mapa->estaciones[j].nombre);
            contador++;
        }
    }
    if (contador == 0) {
        printf("  (No tiene conexiones salientes directas)\n");
    }
}

/**
 * Opcion 3 del Submenu: Lista todas las rutas mas cortas que parten de 'origen'
 * y tienen como maximo N conexiones. La ruta la da por sus numeros (no los nombres).
 */
void listarRutasMaxN(const MapaMetro *mapa, int origen, int maxN) {
    if (origen < 1 || origen > mapa->num_estaciones) {
        printf("\n[ERROR] Estacion de origen invalida.\n");
        return;
    }

    TernaRuta cerrados[MAX_ESTACIONES + 1];
    int cantCerrados = 0;
    calcularRutas(mapa, origen, -1, cerrados, &cantCerrados);

    printf("\nRutas mas cortas desde %d (maximo %d conexiones):\n", origen, maxN);

    int encontradas = 0;
    for (int dest = 1; dest <= mapa->num_estaciones; dest++) {
        if (dest == origen) continue;
        int idx = buscarIndicePorEstacion(cerrados, cantCerrados, dest);
        if (idx != -1 && cerrados[idx].costo <= maxN) {
            int camino[MAX_ESTACIONES + 1];
            int len = reconstruirCamino(cerrados, cantCerrados, origen, dest, camino);
            if (len > 0) {
                printf("  <");
                for (int k = 0; k < len; k++) {
                    printf("%d%s", camino[k], (k < len - 1) ? "," : "");
                }
                printf(">\n");
                encontradas++;
            }
        }
    }
    if (encontradas == 0) {
        printf("  (No hay rutas dentro de ese limite de conexiones)\n");
    }
}

/**
 * Calcula el tiempo estimado en minutos exclusivo para el Metro de Caracas:
 * - 4 minutos por cada tramo entre estaciones.
 * - +3 minutos adicionales por cada estacion intermedia de transferencia.
 */
int calcularTiempoCaracas(const MapaMetro *mapa, const int camino[], int longitud) {
    int tramos = longitud - 1;
    int minutos = tramos * 4;

    for (int i = 1; i < longitud - 1; i++) {
        int estIntermedia = camino[i];
        if (mapa->estaciones[estIntermedia].tipo_parada == 2) {
            minutos += 3;
        }
    }
    return minutos;
}

/**
 * Opcion 4 del Submenu: Lista la ruta mas corta para ir de una estacion
 * (dada por el usuario) a otra (dada por el usuario). Dara sus nombres.
 * Si el mapa es de Caracas, muestra tambien el tiempo estimado.
 * Si 'vozActiva' esta habilitado, narra el resultado por audio.
 */
void mostrarRutaEntreDos(const MapaMetro *mapa, const char *nombreUsuario,
                         int origen, int destino, int vozActiva) {
    if (origen < 1 || origen > mapa->num_estaciones ||
        destino < 1 || destino > mapa->num_estaciones) {
        printf("\n[ERROR] Una o ambas estaciones no existen en el mapa.\n");
        hablarTexto("Error. Una o ambas estaciones no existen en el mapa.", vozActiva);
        return;
    }

    if (origen == destino) {
        printf("\n[INFO] %s, el origen y el destino son la misma estacion: %s.\n",
               nombreUsuario, mapa->estaciones[origen].nombre);
        hablarTexto("El origen y el destino corresponden a la misma estacion.", vozActiva);
        return;
    }

    TernaRuta cerrados[MAX_ESTACIONES + 1];
    int cantCerrados = 0;
    calcularRutas(mapa, origen, destino, cerrados, &cantCerrados);

    int camino[MAX_ESTACIONES + 1];
    int longitud = reconstruirCamino(cerrados, cantCerrados, origen, destino, camino);

    if (longitud == 0) {
        printf("\n[AVISO] %s, no existe ruta desde %s hasta %s.\n",
               nombreUsuario, mapa->estaciones[origen].nombre, mapa->estaciones[destino].nombre);
        if (vozActiva) {
            char msgError[300];
            snprintf(msgError, sizeof(msgError),
                     "%s, no existe ruta disponible desde %s hasta %s.",
                     nombreUsuario, mapa->estaciones[origen].nombre, mapa->estaciones[destino].nombre);
            hablarTexto(msgError, vozActiva);
        }
        return;
    }

    printf("\n====================================================================\n");
    printf("  RUTA MAS CORTA - %s (Consulta de: %s)\n", mapa->nombre_metro, nombreUsuario);
    printf("====================================================================\n  ");
    for (int i = 0; i < longitud; i++) {
        printf("%s%s", mapa->estaciones[camino[i]].nombre, (i < longitud - 1) ? " -> " : "");
    }
    printf("\n--------------------------------------------------------------------\n");
    printf("  Total de conexiones: %d\n", longitud - 1);

    int minutos = 0;
    if (mapa->es_caracas) {
        minutos = calcularTiempoCaracas(mapa, camino, longitud);
        printf("  Tiempo estimado    : %d minutos\n", minutos);
    }
    printf("====================================================================\n");

    if (vozActiva) {
        char mensajeVoz[512];
        if (mapa->es_caracas) {
            snprintf(mensajeVoz, sizeof(mensajeVoz),
                     "%s, la ruta mas corta desde %s hasta %s tiene %d conexiones y un tiempo estimado de %d minutos.",
                     nombreUsuario,
                     mapa->estaciones[origen].nombre,
                     mapa->estaciones[destino].nombre,
                     longitud - 1,
                     minutos);
        } else {
            snprintf(mensajeVoz, sizeof(mensajeVoz),
                     "%s, la ruta mas corta desde %s hasta %s tiene %d conexiones.",
                     nombreUsuario,
                     mapa->estaciones[origen].nombre,
                     mapa->estaciones[destino].nombre,
                     longitud - 1);
        }
        hablarTexto(mensajeVoz, vozActiva);
    }
}

/**
 * Segundo menu del programa cliente con los 6 casos de uso solicitados
 * mas el control para activar o silenciar el asistente de voz en caliente.
 */
void menuOperaciones(MapaMetro *mapa, const char *nombreUsuario, int *vozActiva) {
    int opcion, est1, est2, maxN;
    char buffer[MAX_LINEA];
    char archivoSalida[MAX_NOMBRE];

    do {
        printf("\n----------------------------------------------------\n");
        printf("  MENU DE OPERACIONES: %s\n", mapa->nombre_metro);
        printf("  Usuario: %s | Voz: %s\n", nombreUsuario, (*vozActiva) ? "ON" : "OFF");
        printf("----------------------------------------------------\n");
        printf("  1) Imprimir nombre del metro y todas sus estaciones\n");
        printf("  2) Listar conexiones directas desde una estacion\n");
        printf("  3) Listar rutas mas cortas desde una estacion (max N conexiones)\n");
        printf("  4) Listar ruta mas corta entre dos estaciones\n");
        printf("  5) Exportar mapa y todas las rutas mas cortas a archivo\n");
        printf("  6) Activar / Silenciar asistente de voz\n");
        printf("  7) Volver al menu principal\n");
        printf("----------------------------------------------------\n");
        printf("Seleccione una opcion: ");

        opcion = 0;
        if (fgets(buffer, sizeof(buffer), stdin) != NULL) {
            sscanf(buffer, "%d", &opcion);
        }

        switch (opcion) {
            case 1:
                mostrarEstaciones(mapa);
                break;

            case 2:
                printf("Ingrese el numero de la estacion: ");
                if (fgets(buffer, sizeof(buffer), stdin) != NULL && sscanf(buffer, "%d", &est1) == 1) {
                    mostrarConexionesDirectas(mapa, est1);
                } else {
                    printf("[ERROR] Numero de estacion invalido.\n");
                }
                break;

            case 3:
                printf("Ingrese el numero de la estacion origen: ");
                if (fgets(buffer, sizeof(buffer), stdin) != NULL && sscanf(buffer, "%d", &est1) == 1) {
                    printf("Ingrese el maximo de conexiones (N): ");
                    if (fgets(buffer, sizeof(buffer), stdin) != NULL && sscanf(buffer, "%d", &maxN) == 1) {
                        listarRutasMaxN(mapa, est1, maxN);
                    } else {
                        printf("[ERROR] Numero maximo de conexiones invalido.\n");
                    }
                } else {
                    printf("[ERROR] Estacion de origen invalida.\n");
                }
                break;

            case 4:
                printf("Ingrese el numero de la estacion origen: ");
                if (fgets(buffer, sizeof(buffer), stdin) != NULL && sscanf(buffer, "%d", &est1) == 1) {
                    printf("Ingrese el numero de la estacion destino: ");
                    if (fgets(buffer, sizeof(buffer), stdin) != NULL && sscanf(buffer, "%d", &est2) == 1) {
                        mostrarRutaEntreDos(mapa, nombreUsuario, est1, est2, *vozActiva);
                    } else {
                        printf("[ERROR] Estacion destino invalida.\n");
                    }
                } else {
                    printf("[ERROR] Estacion origen invalida.\n");
                }
                break;

            case 5:
                printf("Ingrese el nombre del archivo de salida (ej. salida.txt): ");
                if (fgets(archivoSalida, MAX_NOMBRE, stdin) != NULL) {
                    limpiarSaltoLinea(archivoSalida);
                    exportarTodasLasRutas(mapa, archivoSalida);
                    if (*vozActiva) {
                        hablarTexto("Archivo de rutas mas cortas exportado exitosamente.", *vozActiva);
                    }
                }
                break;

            case 6:
                *vozActiva = !(*vozActiva);
                printf("\n[INFO] Asistente de voz %s.\n", (*vozActiva) ? "ACTIVADO" : "SILENCIADO");
                if (*vozActiva) {
                    hablarTexto("Asistente de voz activado.", *vozActiva);
                }
                break;

            case 7:
                printf("\nRegresando al menu principal...\n");
                break;

            default:
                printf("\n[ERROR] Opcion invalida.\n");
        }
    } while (opcion != 7);
}