#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <sys/time.h>
#endif

// Estructura para metricas
typedef struct {
    char nombre[30];
    int fallosPagina;
    int aciertosPagina;
    int llamadasSistema;
    int interrupciones;
    long long tiempoEjecucion;
    int memoriaFinal[50];
    int numMarcosFinal;
} Metricas;

// Funcion de tiempo
long long obtenerTiempoActual() {
    #ifdef _WIN32
        FILETIME ft;
        GetSystemTimeAsFileTime(&ft);
        return (long long)ft.dwLowDateTime + ((long long)ft.dwHighDateTime << 32);
    #else
        struct timeval tv;
        gettimeofday(&tv, NULL);
        return tv.tv_sec * 1000000LL + tv.tv_usec;
    #endif
}

// ==================== ALGORITMO OPTIMO (MIN) ====================
Metricas algoritmoOptimo(int numMarcos, int* referencias, int numReferencias) {
    Metricas m;
    strcpy(m.nombre, "Optimo (MIN)");
    m.fallosPagina = 0;
    m.aciertosPagina = 0;
    m.llamadasSistema = 0;
    m.interrupciones = 0;
    
    int memoria[50];
    for (int i = 0; i < numMarcos; i++) memoria[i] = -1;
    
    int paginasEnMemoria = 0;
    
    printf("\n--- Ejecutando Optimo (MIN) ---\n");
    printf("Paso | Pagina | Accion          | Estado Memoria\n");
    printf("-----|--------|-----------------|----------------\n");
    
    long long inicio = obtenerTiempoActual();
    
    for (int i = 0; i < numReferencias; i++) {
        int paginaId = referencias[i];
        m.interrupciones++;
        
        int encontrada = 0;
        for (int j = 0; j < paginasEnMemoria; j++) {
            if (memoria[j] == paginaId) {
                encontrada = 1;
                break;
            }
        }
        
        if (encontrada) {
            m.aciertosPagina++;
            printf("%4d | %6d | Acierto        | [", i+1, paginaId);
        } else {
            m.fallosPagina++;
            m.llamadasSistema++;
            
            if (paginasEnMemoria < numMarcos) {
                memoria[paginasEnMemoria++] = paginaId;
                printf("%4d | %6d | Cargar nueva   | [", i+1, paginaId);
            } else {
                int maxDistancia = -1;
                int indiceReemplazar = 0;
                
                for (int j = 0; j < paginasEnMemoria; j++) {
                    int distancia = numReferencias;
                    for (int k = i + 1; k < numReferencias; k++) {
                        if (referencias[k] == memoria[j]) {
                            distancia = k - i;
                            break;
                        }
                    }
                    
                    if (distancia > maxDistancia) {
                        maxDistancia = distancia;
                        indiceReemplazar = j;
                    }
                }
                
                int reemplazada = memoria[indiceReemplazar];
                memoria[indiceReemplazar] = paginaId;
                printf("%4d | %6d | Reemplazar %3d | [", i+1, paginaId, reemplazada);
            }
        }
        
        for (int j = 0; j < paginasEnMemoria; j++) {
            printf("%d", memoria[j]);
            if (j < paginasEnMemoria - 1) printf(" ");
        }
        printf("]\n");
    }
    
    long long fin = obtenerTiempoActual();
    m.tiempoEjecucion = fin - inicio;
    
    m.numMarcosFinal = paginasEnMemoria;
    for (int i = 0; i < paginasEnMemoria; i++) {
        m.memoriaFinal[i] = memoria[i];
    }
    
    return m;
}

// ==================== ALGORITMO NRU (Not Recently Used) ====================
Metricas algoritmoNRU(int numMarcos, int* referencias, int numReferencias) {
    Metricas m;
    strcpy(m.nombre, "NRU");
    m.fallosPagina = 0;
    m.aciertosPagina = 0;
    m.llamadasSistema = 0;
    m.interrupciones = 0;
    
    typedef struct {
        int id;
        int bitR;
        int bitM;
    } PaginaNRU;
    
    PaginaNRU memoria[50];
    for (int i = 0; i < numMarcos; i++) {
        memoria[i].id = -1;
        memoria[i].bitR = 0;
        memoria[i].bitM = 0;
    }
    
    int paginasEnMemoria = 0;
    int contadorReloj = 0;
    
    printf("\n--- Ejecutando NRU (Not Recently Used) ---\n");
    printf("Paso | Pagina | Accion          | Estado Memoria (R,M)\n");
    printf("-----|--------|-----------------|----------------------\n");
    
    long long inicio = obtenerTiempoActual();
    
    for (int i = 0; i < numReferencias; i++) {
        int paginaId = referencias[i];
        m.interrupciones++;
        contadorReloj++;
        
        // Limpiar bits R cada 5 referencias (simulando interrupcion de reloj)
        if (contadorReloj % 5 == 0) {
            printf("     |        | Limpiar bits R | ");
            for (int j = 0; j < paginasEnMemoria; j++) {
                memoria[j].bitR = 0;
            }
            printf("\n");
        }
        
        int encontrada = -1;
        for (int j = 0; j < paginasEnMemoria; j++) {
            if (memoria[j].id == paginaId) {
                encontrada = j;
                break;
            }
        }
        
        if (encontrada != -1) {
            m.aciertosPagina++;
            memoria[encontrada].bitR = 1;
            // Simulamos que puede ser escritura (aleatorio)
            if (rand() % 2 == 0) memoria[encontrada].bitM = 1;
            printf("%4d | %6d | Acierto (R=1)   | [", i+1, paginaId);
        } else {
            m.fallosPagina++;
            m.llamadasSistema++;
            
            if (paginasEnMemoria < numMarcos) {
                memoria[paginasEnMemoria].id = paginaId;
                memoria[paginasEnMemoria].bitR = 1;
                memoria[paginasEnMemoria].bitM = (rand() % 2 == 0) ? 1 : 0;
                paginasEnMemoria++;
                printf("%4d | %6d | Cargar nueva   | [", i+1, paginaId);
            } else {
                // Clasificar por clase (0-3)
                int clases[4][10];
                int tamanos[4] = {0, 0, 0, 0};
                char* nombreClase[] = {"No ref, No mod", "No ref, Modif", "Ref, No mod", "Ref, Modif"};
                
                for (int j = 0; j < paginasEnMemoria; j++) {
                    int clase = (memoria[j].bitR ? 2 : 0) + (memoria[j].bitM ? 1 : 0);
                    clases[clase][tamanos[clase]++] = j;
                }
                
                // Mostrar clases
                printf("     |        | Clases: ");
                for (int c = 0; c < 4; c++) {
                    if (tamanos[c] > 0) {
                        printf("%s(%d) ", nombreClase[c], tamanos[c]);
                    }
                }
                printf("\n");
                
                // Encontrar primera clase no vacia
                int indiceReemplazar = 0;
                int claseElegida = 0;
                for (int c = 0; c < 4; c++) {
                    if (tamanos[c] > 0) {
                        indiceReemplazar = clases[c][0];
                        claseElegida = c;
                        break;
                    }
                }
                
                int reemplazada = memoria[indiceReemplazar].id;
                memoria[indiceReemplazar].id = paginaId;
                memoria[indiceReemplazar].bitR = 1;
                memoria[indiceReemplazar].bitM = (rand() % 2 == 0) ? 1 : 0;
                printf("%4d | %6d | Reemp %d (Clase %d)| [", i+1, paginaId, reemplazada, claseElegida);
            }
        }
        
        for (int j = 0; j < paginasEnMemoria; j++) {
            printf("%d", memoria[j].id);
            if (memoria[j].bitR) printf("R");
            if (memoria[j].bitM) printf("M");
            if (j < paginasEnMemoria - 1) printf(" ");
        }
        printf("]\n");
    }
    
    long long fin = obtenerTiempoActual();
    m.tiempoEjecucion = fin - inicio;
    
    m.numMarcosFinal = paginasEnMemoria;
    for (int i = 0; i < paginasEnMemoria; i++) {
        m.memoriaFinal[i] = memoria[i].id;
    }
    
    return m;
}

// ==================== ALGORITMO FIFO ====================
Metricas algoritmoFIFO(int numMarcos, int* referencias, int numReferencias) {
    Metricas m;
    strcpy(m.nombre, "FIFO");
    m.fallosPagina = 0;
    m.aciertosPagina = 0;
    m.llamadasSistema = 0;
    m.interrupciones = 0;
    
    int memoria[50];
    int colaFIFO[50];
    int frente = 0, final = 0;
    int paginasEnMemoria = 0;
    
    for (int i = 0; i < numMarcos; i++) {
        memoria[i] = -1;
        colaFIFO[i] = -1;
    }
    
    printf("\n--- Ejecutando FIFO ---\n");
    printf("Paso | Pagina | Accion          | Estado Memoria\n");
    printf("-----|--------|-----------------|----------------\n");
    
    long long inicio = obtenerTiempoActual();
    
    for (int i = 0; i < numReferencias; i++) {
        int paginaId = referencias[i];
        m.interrupciones++;
        
        int encontrada = 0;
        for (int j = 0; j < paginasEnMemoria; j++) {
            if (memoria[j] == paginaId) {
                encontrada = 1;
                break;
            }
        }
        
        if (encontrada) {
            m.aciertosPagina++;
            printf("%4d | %6d | Acierto        | [", i+1, paginaId);
        } else {
            m.fallosPagina++;
            m.llamadasSistema++;
            
            if (paginasEnMemoria < numMarcos) {
                memoria[paginasEnMemoria] = paginaId;
                colaFIFO[final] = paginaId;
                final = (final + 1) % numMarcos;
                paginasEnMemoria++;
                printf("%4d | %6d | Cargar nueva   | [", i+1, paginaId);
            } else {
                int paginaEliminar = colaFIFO[frente];
                for (int j = 0; j < paginasEnMemoria; j++) {
                    if (memoria[j] == paginaEliminar) {
                        memoria[j] = paginaId;
                        break;
                    }
                }
                colaFIFO[frente] = paginaId;
                frente = (frente + 1) % numMarcos;
                printf("%4d | %6d | Reemplazar %3d | [", i+1, paginaId, paginaEliminar);
            }
        }
        
        for (int j = 0; j < paginasEnMemoria; j++) {
            printf("%d", memoria[j]);
            if (j < paginasEnMemoria - 1) printf(" ");
        }
        printf("]\n");
    }
    
    long long fin = obtenerTiempoActual();
    m.tiempoEjecucion = fin - inicio;
    
    m.numMarcosFinal = paginasEnMemoria;
    for (int i = 0; i < paginasEnMemoria; i++) {
        m.memoriaFinal[i] = memoria[i];
    }
    
    return m;
}

// ==================== ALGORITMO SEGUNDA OPORTUNIDAD ====================
Metricas algoritmoSegundaOportunidad(int numMarcos, int* referencias, int numReferencias) {
    Metricas m;
    strcpy(m.nombre, "Segunda Oportunidad");
    m.fallosPagina = 0;
    m.aciertosPagina = 0;
    m.llamadasSistema = 0;
    m.interrupciones = 0;
    
    typedef struct {
        int id;
        int bitR;
    } PaginaSO;
    
    PaginaSO memoria[50];
    int orden[50]; // Cola circular para orden FIFO
    int frente = 0, final = 0;
    int paginasEnMemoria = 0;
    
    for (int i = 0; i < numMarcos; i++) {
        memoria[i].id = -1;
        memoria[i].bitR = 0;
        orden[i] = -1;
    }
    
    printf("\n--- Ejecutando Segunda Oportunidad ---\n");
    printf("Paso | Pagina | Accion          | Estado Memoria (R)\n");
    printf("-----|--------|-----------------|--------------------\n");
    
    long long inicio = obtenerTiempoActual();
    
    for (int i = 0; i < numReferencias; i++) {
        int paginaId = referencias[i];
        m.interrupciones++;
        
        int encontrada = -1;
        for (int j = 0; j < paginasEnMemoria; j++) {
            if (memoria[j].id == paginaId) {
                encontrada = j;
                break;
            }
        }
        
        if (encontrada != -1) {
            m.aciertosPagina++;
            memoria[encontrada].bitR = 1;
            printf("%4d | %6d | Acierto (R=1)  | [", i+1, paginaId);
        } else {
            m.fallosPagina++;
            m.llamadasSistema++;
            
            if (paginasEnMemoria < numMarcos) {
                memoria[paginasEnMemoria].id = paginaId;
                memoria[paginasEnMemoria].bitR = 1;
                orden[final] = paginaId;
                final = (final + 1) % numMarcos;
                paginasEnMemoria++;
                printf("%4d | %6d | Cargar nueva   | [", i+1, paginaId);
            } else {
                int reemplazada = -1;
                while (1) {
                    int paginaActual = orden[frente];
                    // Encontrar indice de la pagina en memoria
                    int idx = -1;
                    for (int j = 0; j < paginasEnMemoria; j++) {
                        if (memoria[j].id == paginaActual) {
                            idx = j;
                            break;
                        }
                    }
                    
                    if (memoria[idx].bitR == 0) {
                        reemplazada = paginaActual;
                        memoria[idx].id = paginaId;
                        memoria[idx].bitR = 1;
                        orden[frente] = paginaId;
                        frente = (frente + 1) % numMarcos;
                        final = (final + 1) % numMarcos;
                        break;
                    } else {
                        printf("     |        | Dar oportunidad a %d |\n", paginaActual);
                        memoria[idx].bitR = 0;
                        // Mover al final
                        orden[frente] = paginaActual;
                        frente = (frente + 1) % numMarcos;
                        final = (final + 1) % numMarcos;
                    }
                }
                printf("%4d | %6d | Reemplazar %3d | [", i+1, paginaId, reemplazada);
            }
        }
        
        for (int j = 0; j < paginasEnMemoria; j++) {
            printf("%d", memoria[j].id);
            if (memoria[j].bitR) printf("(R)");
            if (j < paginasEnMemoria - 1) printf(" ");
        }
        printf("]\n");
    }
    
    long long fin = obtenerTiempoActual();
    m.tiempoEjecucion = fin - inicio;
    
    m.numMarcosFinal = paginasEnMemoria;
    for (int i = 0; i < paginasEnMemoria; i++) {
        m.memoriaFinal[i] = memoria[i].id;
    }
    
    return m;
}

// ==================== ALGORITMO RELOJ ====================
Metricas algoritmoReloj(int numMarcos, int* referencias, int numReferencias) {
    Metricas m;
    strcpy(m.nombre, "Reloj");
    m.fallosPagina = 0;
    m.aciertosPagina = 0;
    m.llamadasSistema = 0;
    m.interrupciones = 0;
    
    typedef struct {
        int id;
        int bitR;
    } EntradaReloj;
    
    EntradaReloj memoria[50];
    for (int i = 0; i < numMarcos; i++) {
        memoria[i].id = -1;
        memoria[i].bitR = 0;
    }
    
    int puntero = 0;
    int paginasEnMemoria = 0;
    
    printf("\n--- Ejecutando Reloj ---\n");
    printf("Paso | Pagina | Accion          | Estado Memoria (R)  | Puntero\n");
    printf("-----|--------|-----------------|---------------------|--------\n");
    
    long long inicio = obtenerTiempoActual();
    
    for (int i = 0; i < numReferencias; i++) {
        int paginaId = referencias[i];
        m.interrupciones++;
        
        int encontrada = -1;
        for (int j = 0; j < paginasEnMemoria; j++) {
            if (memoria[j].id == paginaId) {
                encontrada = j;
                break;
            }
        }
        
        if (encontrada != -1) {
            m.aciertosPagina++;
            memoria[encontrada].bitR = 1;
            printf("%4d | %6d | Acierto (R=1)  | [", i+1, paginaId);
        } else {
            m.fallosPagina++;
            m.llamadasSistema++;
            
            if (paginasEnMemoria < numMarcos) {
                memoria[paginasEnMemoria].id = paginaId;
                memoria[paginasEnMemoria].bitR = 1;
                paginasEnMemoria++;
                printf("%4d | %6d | Cargar nueva   | [", i+1, paginaId);
            } else {
                int reemplazada = -1;
                int vueltas = 0;
                while (1) {
                    if (memoria[puntero].bitR == 0) {
                        reemplazada = memoria[puntero].id;
                        memoria[puntero].id = paginaId;
                        memoria[puntero].bitR = 1;
                        printf("%4d | %6d | Reemp %d (p%2d) | [", 
                               i+1, paginaId, reemplazada, puntero);
                        puntero = (puntero + 1) % numMarcos;
                        break;
                    } else {
                        memoria[puntero].bitR = 0;
                        puntero = (puntero + 1) % numMarcos;
                        vueltas++;
                    }
                }
            }
        }
        
        for (int j = 0; j < paginasEnMemoria; j++) {
            printf("%d", memoria[j].id);
            if (memoria[j].bitR) printf("(R)");
            if (j < paginasEnMemoria - 1) printf(" ");
        }
        printf("] | Puntero:%d\n", puntero);
    }
    
    long long fin = obtenerTiempoActual();
    m.tiempoEjecucion = fin - inicio;
    
    m.numMarcosFinal = paginasEnMemoria;
    for (int i = 0; i < paginasEnMemoria; i++) {
        m.memoriaFinal[i] = memoria[i].id;
    }
    
    return m;
}

// ==================== ALGORITMO LRU ====================
Metricas algoritmoLRU(int numMarcos, int* referencias, int numReferencias) {
    Metricas m;
    strcpy(m.nombre, "LRU");
    m.fallosPagina = 0;
    m.aciertosPagina = 0;
    m.llamadasSistema = 0;
    m.interrupciones = 0;
    
    typedef struct {
        int id;
        int tiempo;
    } PaginaLRU;
    
    PaginaLRU memoria[50];
    for (int i = 0; i < numMarcos; i++) {
        memoria[i].id = -1;
        memoria[i].tiempo = 0;
    }
    
    int tiempo = 0;
    int paginasEnMemoria = 0;
    
    printf("\n--- Ejecutando LRU ---\n");
    printf("Paso | Pagina | Accion          | Estado Memoria (tiempo)\n");
    printf("-----|--------|-----------------|-------------------------\n");
    
    long long inicio = obtenerTiempoActual();
    
    for (int i = 0; i < numReferencias; i++) {
        int paginaId = referencias[i];
        m.interrupciones++;
        tiempo++;
        
        int encontrada = -1;
        for (int j = 0; j < paginasEnMemoria; j++) {
            if (memoria[j].id == paginaId) {
                encontrada = j;
                break;
            }
        }
        
        if (encontrada != -1) {
            m.aciertosPagina++;
            memoria[encontrada].tiempo = tiempo;
            printf("%4d | %6d | Acierto t=%3d  | [", i+1, paginaId, tiempo);
        } else {
            m.fallosPagina++;
            m.llamadasSistema++;
            
            if (paginasEnMemoria < numMarcos) {
                memoria[paginasEnMemoria].id = paginaId;
                memoria[paginasEnMemoria].tiempo = tiempo;
                paginasEnMemoria++;
                printf("%4d | %6d | Cargar nueva   | [", i+1, paginaId);
            } else {
                int minTiempo = tiempo;
                int indiceLRU = 0;
                for (int j = 0; j < paginasEnMemoria; j++) {
                    if (memoria[j].tiempo < minTiempo) {
                        minTiempo = memoria[j].tiempo;
                        indiceLRU = j;
                    }
                }
                int reemplazada = memoria[indiceLRU].id;
                memoria[indiceLRU].id = paginaId;
                memoria[indiceLRU].tiempo = tiempo;
                printf("%4d | %6d | Reemp %d (t=%3d)| [", 
                       i+1, paginaId, reemplazada, minTiempo);
            }
        }
        
        for (int j = 0; j < paginasEnMemoria; j++) {
            printf("%d", memoria[j].id);
            if (j < paginasEnMemoria - 1) printf(" ");
        }
        printf("]\n");
    }
    
    long long fin = obtenerTiempoActual();
    m.tiempoEjecucion = fin - inicio;
    
    m.numMarcosFinal = paginasEnMemoria;
    for (int i = 0; i < paginasEnMemoria; i++) {
        m.memoriaFinal[i] = memoria[i].id;
    }
    
    return m;
}

// ==================== ALGORITMO NFU (Not Frequently Used) ====================
Metricas algoritmoNFU(int numMarcos, int* referencias, int numReferencias) {
    Metricas m;
    strcpy(m.nombre, "NFU");
    m.fallosPagina = 0;
    m.aciertosPagina = 0;
    m.llamadasSistema = 0;
    m.interrupciones = 0;
    
    typedef struct {
        int id;
        int contador;
        int bitR;
    } PaginaNFU;
    
    PaginaNFU memoria[50];
    for (int i = 0; i < numMarcos; i++) {
        memoria[i].id = -1;
        memoria[i].contador = 0;
        memoria[i].bitR = 0;
    }
    
    int paginasEnMemoria = 0;
    int pulsosReloj = 0;
    
    printf("\n--- Ejecutando NFU (Not Frequently Used) ---\n");
    printf("Paso | Pagina | Accion          | Contadores\n");
    printf("-----|--------|-----------------|--------------------------\n");
    
    long long inicio = obtenerTiempoActual();
    
    for (int i = 0; i < numReferencias; i++) {
        int paginaId = referencias[i];
        m.interrupciones++;
        pulsosReloj++;
        
        // Simular pulso de reloj cada 3 referencias
        if (pulsosReloj % 3 == 0) {
            printf("     |        | PULSO RELOJ    | ");
            for (int j = 0; j < paginasEnMemoria; j++) {
                memoria[j].contador += memoria[j].bitR;
                memoria[j].bitR = 0;
                printf("P%d:%d ", memoria[j].id, memoria[j].contador);
            }
            printf("\n");
        }
        
        int encontrada = -1;
        for (int j = 0; j < paginasEnMemoria; j++) {
            if (memoria[j].id == paginaId) {
                encontrada = j;
                break;
            }
        }
        
        if (encontrada != -1) {
            m.aciertosPagina++;
            memoria[encontrada].bitR = 1;
            printf("%4d | %6d | Acierto (R=1)  | ", i+1, paginaId);
        } else {
            m.fallosPagina++;
            m.llamadasSistema++;
            
            if (paginasEnMemoria < numMarcos) {
                memoria[paginasEnMemoria].id = paginaId;
                memoria[paginasEnMemoria].bitR = 1;
                memoria[paginasEnMemoria].contador = 0;
                paginasEnMemoria++;
                printf("%4d | %6d | Cargar nueva   | ", i+1, paginaId);
            } else {
                // Encontrar pagina con contador mas bajo
                int minContador = 999999;
                int indiceReemplazar = 0;
                for (int j = 0; j < paginasEnMemoria; j++) {
                    if (memoria[j].contador < minContador) {
                        minContador = memoria[j].contador;
                        indiceReemplazar = j;
                    }
                }
                int reemplazada = memoria[indiceReemplazar].id;
                memoria[indiceReemplazar].id = paginaId;
                memoria[indiceReemplazar].bitR = 1;
                memoria[indiceReemplazar].contador = 0;
                printf("%4d | %6d | Reemp %d (c=%d)| ", 
                       i+1, paginaId, reemplazada, minContador);
            }
        }
        
        // Mostrar contadores
        for (int j = 0; j < paginasEnMemoria; j++) {
            printf("P%d:%d ", memoria[j].id, memoria[j].contador);
            if (memoria[j].bitR) printf("(R) ");
        }
        printf("\n");
    }
    
    long long fin = obtenerTiempoActual();
    m.tiempoEjecucion = fin - inicio;
    
    m.numMarcosFinal = paginasEnMemoria;
    for (int i = 0; i < paginasEnMemoria; i++) {
        m.memoriaFinal[i] = memoria[i].id;
    }
    
    return m;
}

// ==================== ALGORITMO ENVEJECIMIENTO (AGING) ====================
Metricas algoritmoEnvejecimiento(int numMarcos, int* referencias, int numReferencias) {
    Metricas m;
    strcpy(m.nombre, "Envejecimiento");
    m.fallosPagina = 0;
    m.aciertosPagina = 0;
    m.llamadasSistema = 0;
    m.interrupciones = 0;
    
    typedef struct {
        int id;
        unsigned char contador;  // 8 bits
        int bitR;
    } PaginaAging;
    
    PaginaAging memoria[50];
    for (int i = 0; i < numMarcos; i++) {
        memoria[i].id = -1;
        memoria[i].contador = 0;
        memoria[i].bitR = 0;
    }
    
    int paginasEnMemoria = 0;
    int pulsosReloj = 0;
    
    printf("\n--- Ejecutando Envejecimiento (Aging) ---\n");
    printf("Paso | Pagina | Accion          | Contadores (bin/dec)\n");
    printf("-----|--------|-----------------|-------------------------\n");
    
    long long inicio = obtenerTiempoActual();
    
    for (int i = 0; i < numReferencias; i++) {
        int paginaId = referencias[i];
        m.interrupciones++;
        pulsosReloj++;
        
        // Simular pulso de reloj cada 3 referencias
        if (pulsosReloj % 3 == 0) {
            printf("     |        | PULSO RELOJ    | ");
            for (int j = 0; j < paginasEnMemoria; j++) {
                // Desplazar a la derecha y agregar bit R a la izquierda
                memoria[j].contador >>= 1;
                if (memoria[j].bitR) {
                    memoria[j].contador |= 0x80;  // Poner bit mas significativo
                }
                memoria[j].bitR = 0;
                printf("P%d:%02x/%d ", memoria[j].id, memoria[j].contador, memoria[j].contador);
            }
            printf("\n");
        }
        
        int encontrada = -1;
        for (int j = 0; j < paginasEnMemoria; j++) {
            if (memoria[j].id == paginaId) {
                encontrada = j;
                break;
            }
        }
        
        if (encontrada != -1) {
            m.aciertosPagina++;
            memoria[encontrada].bitR = 1;
            printf("%4d | %6d | Acierto (R=1)  | ", i+1, paginaId);
        } else {
            m.fallosPagina++;
            m.llamadasSistema++;
            
            if (paginasEnMemoria < numMarcos) {
                memoria[paginasEnMemoria].id = paginaId;
                memoria[paginasEnMemoria].bitR = 1;
                memoria[paginasEnMemoria].contador = 0;
                paginasEnMemoria++;
                printf("%4d | %6d | Cargar nueva   | ", i+1, paginaId);
            } else {
                // Encontrar pagina con contador mas bajo
                int minContador = 256;
                int indiceReemplazar = 0;
                for (int j = 0; j < paginasEnMemoria; j++) {
                    if (memoria[j].contador < minContador) {
                        minContador = memoria[j].contador;
                        indiceReemplazar = j;
                    }
                }
                int reemplazada = memoria[indiceReemplazar].id;
                memoria[indiceReemplazar].id = paginaId;
                memoria[indiceReemplazar].bitR = 1;
                memoria[indiceReemplazar].contador = 0;
                printf("%4d | %6d | Reemp %d (c=%d)| ", 
                       i+1, paginaId, reemplazada, minContador);
            }
        }
        
        // Mostrar contadores
        for (int j = 0; j < paginasEnMemoria; j++) {
            printf("P%d:%02x/%d ", memoria[j].id, memoria[j].contador, memoria[j].contador);
            if (memoria[j].bitR) printf("(R) ");
        }
        printf("\n");
    }
    
    long long fin = obtenerTiempoActual();
    m.tiempoEjecucion = fin - inicio;
    
    m.numMarcosFinal = paginasEnMemoria;
    for (int i = 0; i < paginasEnMemoria; i++) {
        m.memoriaFinal[i] = memoria[i].id;
    }
    
    return m;
}

// ==================== ALGORITMO CONJUNTO DE TRABAJO (Working Set) ====================
Metricas algoritmoConjuntoTrabajo(int numMarcos, int* referencias, int numReferencias) {
    Metricas m;
    strcpy(m.nombre, "Conjunto Trabajo");
    m.fallosPagina = 0;
    m.aciertosPagina = 0;
    m.llamadasSistema = 0;
    m.interrupciones = 0;
    
    typedef struct {
        int id;
        int tiempoUltimoUso;
        int bitR;
    } PaginaWS;
    
    PaginaWS memoria[50];
    for (int i = 0; i < numMarcos; i++) {
        memoria[i].id = -1;
        memoria[i].tiempoUltimoUso = 0;
        memoria[i].bitR = 0;
    }
    
    int paginasEnMemoria = 0;
    int tiempoVirtual = 0;
    int tau = 5;  // Ventana de tiempo del conjunto de trabajo
    
    printf("\n--- Ejecutando Conjunto de Trabajo (Working Set) ---\n");
    printf("Paso | Pagina | Accion          | Estado (tiempo R) tau=%d\n", tau);
    printf("-----|--------|-----------------|-------------------------\n");
    
    long long inicio = obtenerTiempoActual();
    
    for (int i = 0; i < numReferencias; i++) {
        int paginaId = referencias[i];
        m.interrupciones++;
        tiempoVirtual++;
        
        int encontrada = -1;
        for (int j = 0; j < paginasEnMemoria; j++) {
            if (memoria[j].id == paginaId) {
                encontrada = j;
                break;
            }
        }
        
        if (encontrada != -1) {
            m.aciertosPagina++;
            memoria[encontrada].bitR = 1;
            memoria[encontrada].tiempoUltimoUso = tiempoVirtual;
            printf("%4d | %6d | Acierto (R=1)  | ", i+1, paginaId);
        } else {
            m.fallosPagina++;
            m.llamadasSistema++;
            
            if (paginasEnMemoria < numMarcos) {
                memoria[paginasEnMemoria].id = paginaId;
                memoria[paginasEnMemoria].bitR = 1;
                memoria[paginasEnMemoria].tiempoUltimoUso = tiempoVirtual;
                paginasEnMemoria++;
                printf("%4d | %6d | Cargar nueva   | ", i+1, paginaId);
            } else {
                // Buscar pagina que no este en conjunto de trabajo
                int indiceReemplazar = -1;
                int maxEdad = -1;
                
                for (int j = 0; j < paginasEnMemoria; j++) {
                    int edad = tiempoVirtual - memoria[j].tiempoUltimoUso;
                    
                    if (memoria[j].bitR == 0 && edad > tau) {
                        // Esta pagina no esta en conjunto de trabajo
                        indiceReemplazar = j;
                        break;
                    } else if (memoria[j].bitR == 0 && edad > maxEdad) {
                        // Recordar la mas antigua por si acaso
                        maxEdad = edad;
                        indiceReemplazar = j;
                    }
                }
                
                if (indiceReemplazar == -1) {
                    // Todas estan en conjunto de trabajo, elegir una al azar
                    indiceReemplazar = 0;
                }
                
                int reemplazada = memoria[indiceReemplazar].id;
                memoria[indiceReemplazar].id = paginaId;
                memoria[indiceReemplazar].bitR = 1;
                memoria[indiceReemplazar].tiempoUltimoUso = tiempoVirtual;
                printf("%4d | %6d | Reemp %d (e%d)  | ", 
                       i+1, paginaId, reemplazada, tiempoVirtual - memoria[indiceReemplazar].tiempoUltimoUso);
            }
        }
        
        // Mostrar estado
        for (int j = 0; j < paginasEnMemoria; j++) {
            printf("P%d:t%d", memoria[j].id, memoria[j].tiempoUltimoUso);
            if (memoria[j].bitR) printf("R");
            printf(" ");
        }
        printf("\n");
    }
    
    long long fin = obtenerTiempoActual();
    m.tiempoEjecucion = fin - inicio;
    
    m.numMarcosFinal = paginasEnMemoria;
    for (int i = 0; i < paginasEnMemoria; i++) {
        m.memoriaFinal[i] = memoria[i].id;
    }
    
    return m;
}

// ==================== ALGORITMO WSCLOCK ====================
Metricas algoritmoWSClock(int numMarcos, int* referencias, int numReferencias) {
    Metricas m;
    strcpy(m.nombre, "WSClock");
    m.fallosPagina = 0;
    m.aciertosPagina = 0;
    m.llamadasSistema = 0;
    m.interrupciones = 0;
    
    typedef struct {
        int id;
        int tiempoUltimoUso;
        int bitR;
        int bitM;
    } PaginaWSClock;
    
    PaginaWSClock memoria[50];
    for (int i = 0; i < numMarcos; i++) {
        memoria[i].id = -1;
        memoria[i].tiempoUltimoUso = 0;
        memoria[i].bitR = 0;
        memoria[i].bitM = 0;
    }
    
    int paginasEnMemoria = 0;
    int puntero = 0;
    int tiempoVirtual = 0;
    int tau = 5;  // Ventana de tiempo
    
    printf("\n--- Ejecutando WSClock ---\n");
    printf("Paso | Pagina | Accion          | Estado (R,M,tiempo) tau=%d\n", tau);
    printf("-----|--------|-----------------|----------------------------\n");
    
    long long inicio = obtenerTiempoActual();
    
    for (int i = 0; i < numReferencias; i++) {
        int paginaId = referencias[i];
        m.interrupciones++;
        tiempoVirtual++;
        
        int encontrada = -1;
        for (int j = 0; j < paginasEnMemoria; j++) {
            if (memoria[j].id == paginaId) {
                encontrada = j;
                break;
            }
        }
        
        if (encontrada != -1) {
            m.aciertosPagina++;
            memoria[encontrada].bitR = 1;
            memoria[encontrada].tiempoUltimoUso = tiempoVirtual;
            if (rand() % 2 == 0) memoria[encontrada].bitM = 1;
            printf("%4d | %6d | Acierto (R=1)  | ", i+1, paginaId);
        } else {
            m.fallosPagina++;
            m.llamadasSistema++;
            
            if (paginasEnMemoria < numMarcos) {
                memoria[paginasEnMemoria].id = paginaId;
                memoria[paginasEnMemoria].bitR = 1;
                memoria[paginasEnMemoria].bitM = (rand() % 2 == 0) ? 1 : 0;
                memoria[paginasEnMemoria].tiempoUltimoUso = tiempoVirtual;
                paginasEnMemoria++;
                printf("%4d | %6d | Cargar nueva   | ", i+1, paginaId);
            } else {
                int reemplazada = -1;
                int vueltas = 0;
                
                while (reemplazada == -1 && vueltas < numMarcos * 2) {
                    if (memoria[puntero].bitR == 1) {
                        memoria[puntero].bitR = 0;
                        memoria[puntero].tiempoUltimoUso = tiempoVirtual;
                        printf("     |        | R=1, mover puntero |\n");
                        puntero = (puntero + 1) % numMarcos;
                    } else {
                        int edad = tiempoVirtual - memoria[puntero].tiempoUltimoUso;
                        if (edad > tau) {
                            if (memoria[puntero].bitM == 0) {
                                reemplazada = memoria[puntero].id;
                                memoria[puntero].id = paginaId;
                                memoria[puntero].bitR = 1;
                                memoria[puntero].bitM = (rand() % 2 == 0) ? 1 : 0;
                                memoria[puntero].tiempoUltimoUso = tiempoVirtual;
                                printf("%4d | %6d | Reemp %d (e%d,l) | ", 
                                       i+1, paginaId, reemplazada, edad);
                            } else {
                                printf("     |        | Pagina %d sucia, programar escritura |\n", 
                                       memoria[puntero].id);
                                memoria[puntero].bitM = 0;  // Simular escritura completada
                                puntero = (puntero + 1) % numMarcos;
                            }
                        } else {
                            puntero = (puntero + 1) % numMarcos;
                        }
                    }
                    vueltas++;
                }
                
                if (reemplazada == -1) {
                    // No se encontro, elegir la actual
                    reemplazada = memoria[puntero].id;
                    memoria[puntero].id = paginaId;
                    memoria[puntero].bitR = 1;
                    memoria[puntero].tiempoUltimoUso = tiempoVirtual;
                    printf("%4d | %6d | Reemp %d (fallback) | ", i+1, paginaId, reemplazada);
                }
            }
        }
        
        // Mostrar estado
        for (int j = 0; j < paginasEnMemoria; j++) {
            printf("P%d:", memoria[j].id);
            if (memoria[j].bitR) printf("R");
            if (memoria[j].bitM) printf("M");
            printf("t%d ", memoria[j].tiempoUltimoUso);
        }
        printf("| Puntero:%d\n", puntero);
    }
    
    long long fin = obtenerTiempoActual();
    m.tiempoEjecucion = fin - inicio;
    
    m.numMarcosFinal = paginasEnMemoria;
    for (int i = 0; i < paginasEnMemoria; i++) {
        m.memoriaFinal[i] = memoria[i].id;
    }
    
    return m;
}

// Funcion para mostrar metricas
void mostrarMetricas(Metricas m) {
    int totalReferencias = m.fallosPagina + m.aciertosPagina;
    float tasaFallos = totalReferencias > 0 ? 
                      (m.fallosPagina * 100.0f / totalReferencias) : 0;
    
    printf("\n=== METRICAS FINALES ===\n");
    printf("Algoritmo: %s\n", m.nombre);
    printf("----------------------------------------\n");
    printf("Recursos utilizados (marcos): %d\n", m.numMarcosFinal);
    printf("Tiempo de ejecucion: %lld us\n", m.tiempoEjecucion);
    printf("Llamadas al sistema: %d\n", m.llamadasSistema);
    printf("Interrupciones: %d\n", m.interrupciones);
    printf("Fallos de pagina: %d\n", m.fallosPagina);
    printf("Aciertos de pagina: %d\n", m.aciertosPagina);
    printf("Total referencias: %d\n", totalReferencias);
    printf("Tasa de fallos: %.2f%%\n", tasaFallos);
    
    printf("Estado final de memoria: [");
    for (int i = 0; i < m.numMarcosFinal; i++) {
        printf("%d", m.memoriaFinal[i]);
        if (i < m.numMarcosFinal - 1) printf(" ");
    }
    printf("]\n");
}

// Funcion para mostrar tabla comparativa
void mostrarTablaComparativa(Metricas metricas[], int numAlgoritmos) {
    printf("\n=== TABLA COMPARATIVA DE ALGORITMOS ===\n");
    printf("%-22s | %6s | %8s | %8s | %8s | %6s\n", 
           "Algoritmo", "Fallos", "Aciertos", "Llamadas", "Interrupc", "Tasa%%");
    printf("------------------------|--------|----------|----------|----------|--------\n");
    
    for (int i = 0; i < numAlgoritmos; i++) {
        int total = metricas[i].fallosPagina + metricas[i].aciertosPagina;
        float tasa = total > 0 ? (metricas[i].fallosPagina * 100.0f / total) : 0;
        printf("%-22s | %6d | %8d | %8d | %8d | %6.2f%%\n", 
               metricas[i].nombre,
               metricas[i].fallosPagina,
               metricas[i].aciertosPagina,
               metricas[i].llamadasSistema,
               metricas[i].interrupciones,
               tasa);
    }
}

// Menu principal
int main() {
    int opcion, numMarcos, numReferencias;
    int referencias[100];
    
    printf("===========================================================\n");
    printf("  SIMULADOR DE ALGORITMOS DE REEMPLAZO DE PAGINAS\n");
    printf("  (Implementa todos los algoritmos del texto)\n");
    printf("===========================================================\n\n");
    
    // Semilla para numeros aleatorios
    srand(time(NULL));
    
    // Ingresar parametros
    printf("Ingrese el numero de marcos de pagina: ");
    scanf("%d", &numMarcos);
    
    printf("Ingrese el numero de referencias: ");
    scanf("%d", &numReferencias);
    
    printf("\nIngrese las referencias (separadas por espacio):\n");
    for (int i = 0; i < numReferencias; i++) {
        scanf("%d", &referencias[i]);
    }
    
    printf("\nReferencias ingresadas: ");
    for (int i = 0; i < numReferencias; i++) {
        printf("%d ", referencias[i]);
    }
    printf("\n");
    
    // Menu de algoritmos
    do {
        printf("\n===========================================================\n");
        printf("ALGORITMOS DISPONIBLES:\n");
        printf(" 1. Optimo (MIN) - No implementable pero punto de comparacion\n");
        printf(" 2. NRU (Not Recently Used) - Aproximacion burda de LRU\n");
        printf(" 3. FIFO (First In, First Out) - Podria descartar paginas importantes\n");
        printf(" 4. Segunda Oportunidad - Gran mejora sobre FIFO\n");
        printf(" 5. Reloj - Implementacion realista de segunda oportunidad\n");
        printf(" 6. LRU (Least Recently Used) - Excelente pero dificil\n");
        printf(" 7. NFU (Not Frequently Used) - Aproximacion burda a LRU\n");
        printf(" 8. Envejecimiento (Aging) - Eficiente y buena aproximacion a LRU\n");
        printf(" 9. Conjunto de Trabajo (Working Set) - Costoso de implementar\n");
        printf("10. WSClock - Eficientemente bueno\n");
        printf("11. Ejecutar TODOS los algoritmos\n");
        printf("0. Salir\n");
        printf("===========================================================\n");
        printf("Seleccione una opcion: ");
        scanf("%d", &opcion);
        
        Metricas resultado;
        
        switch(opcion) {
            case 1:
                resultado = algoritmoOptimo(numMarcos, referencias, numReferencias);
                mostrarMetricas(resultado);
                break;
                
            case 2:
                resultado = algoritmoNRU(numMarcos, referencias, numReferencias);
                mostrarMetricas(resultado);
                break;
                
            case 3:
                resultado = algoritmoFIFO(numMarcos, referencias, numReferencias);
                mostrarMetricas(resultado);
                break;
                
            case 4:
                resultado = algoritmoSegundaOportunidad(numMarcos, referencias, numReferencias);
                mostrarMetricas(resultado);
                break;
                
            case 5:
                resultado = algoritmoReloj(numMarcos, referencias, numReferencias);
                mostrarMetricas(resultado);
                break;
                
            case 6:
                resultado = algoritmoLRU(numMarcos, referencias, numReferencias);
                mostrarMetricas(resultado);
                break;
                
            case 7:
                resultado = algoritmoNFU(numMarcos, referencias, numReferencias);
                mostrarMetricas(resultado);
                break;
                
            case 8:
                resultado = algoritmoEnvejecimiento(numMarcos, referencias, numReferencias);
                mostrarMetricas(resultado);
                break;
                
            case 9:
                resultado = algoritmoConjuntoTrabajo(numMarcos, referencias, numReferencias);
                mostrarMetricas(resultado);
                break;
                
            case 10:
                resultado = algoritmoWSClock(numMarcos, referencias, numReferencias);
                mostrarMetricas(resultado);
                break;
                
            case 11: {
                printf("\n=== EJECUTANDO TODOS LOS ALGORITMOS ===\n");
                printf("Esto puede tomar unos momentos...\n");
                
                Metricas resultados[10];
                resultados[0] = algoritmoOptimo(numMarcos, referencias, numReferencias);
                resultados[1] = algoritmoNRU(numMarcos, referencias, numReferencias);
                resultados[2] = algoritmoFIFO(numMarcos, referencias, numReferencias);
                resultados[3] = algoritmoSegundaOportunidad(numMarcos, referencias, numReferencias);
                resultados[4] = algoritmoReloj(numMarcos, referencias, numReferencias);
                resultados[5] = algoritmoLRU(numMarcos, referencias, numReferencias);
                resultados[6] = algoritmoNFU(numMarcos, referencias, numReferencias);
                resultados[7] = algoritmoEnvejecimiento(numMarcos, referencias, numReferencias);
                resultados[8] = algoritmoConjuntoTrabajo(numMarcos, referencias, numReferencias);
                resultados[9] = algoritmoWSClock(numMarcos, referencias, numReferencias);
                
                mostrarTablaComparativa(resultados, 10);
                break;
            }
            
            case 0:
                printf("Saliendo...\n");
                break;
                
            default:
                printf("Opcion no valida\n");
        }
        
    } while(opcion != 0);
    
    return 0;
}