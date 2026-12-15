#include <stdio.h>
#include <string.h>
#include <math.h>

#define MAX_LEITURAS 100
#define TAM_LINHA 200
#define MOSTRAR_INSTANTES 1   

struct Sensor {
    char id[10];
    double ganho;
    double desvio;
    double temp_min;
    double temp_max;
};

struct Sensor sensores[] = {
    {"TEMP1", 260, -20, -10, 190},
    {"TEMP2", 250, -15,   0, 150},
    {"TEMP3", 240, -10, -10, 100}
};
#define NUM_SENSORES (int)(sizeof(sensores) / sizeof(sensores[0]))

struct Leitura {
    int sensor;      
    int instante;
    int valor;
    double temp;
};

struct Leitura leituras[MAX_LEITURAS];
int num_leituras = 0;


int procurar_sensor(char *id) {
    int i;
    for (i = 0; i < NUM_SENSORES; i++) {
        if (strcmp(sensores[i].id, id) == 0) {
            return i;
        }
    }
    return -1;
}


int e_inteiro(char *texto) {
    int i = 0;
    if (texto[0] == '-' || texto[0] == '+') {
        i = 1;
    }
    if (texto[i] == '\0') {
        return 0;
    }
    while (texto[i] != '\0') {
        if (texto[i] < '0' || texto[i] > '9') {
            return 0;
        }
        i++;
    }
    return 1;
}


double calcular_temperatura(int sensor, int valor) {
    return sensores[sensor].ganho * valor / 1023 + sensores[sensor].desvio;
}


int e_duplicada(int sensor, int instante) {
    int i;
    for (i = 0; i < num_leituras; i++) {
        if (leituras[i].sensor == sensor && leituras[i].instante == instante) {
            return 1;
        }
    }
    return 0;
}


int tratar_linha(char *linha) {
    char t1[TAM_LINHA], t2[TAM_LINHA], t3[TAM_LINHA], t4[TAM_LINHA];
    int n, sensor, instante, valor;
    double temp;

    n = sscanf(linha, "%s %s %s %s", t1, t2, t3, t4);

    if (n < 1) {
        return 0;               
    }
    if (strcmp(t1, "FIM") == 0) {
        return 1;
    }

    sensor = procurar_sensor(t1);
    if (sensor == -1) {
        printf("Sensor desconhecido\n");
        return 0;
    }

    
    if (n != 3 || !e_inteiro(t2) || !e_inteiro(t3)) {
        printf("Linha inválida\n");
        return 0;
    }

    sscanf(t2, "%d", &instante);
    sscanf(t3, "%d", &valor);

    temp = calcular_temperatura(sensor, valor);
    if (valor < 0 || valor > 1023 || temp < sensores[sensor].temp_min || temp > sensores[sensor].temp_max) {
        printf("Valor fora da gama\n");
        return 0;
    }

    if (e_duplicada(sensor, instante)) {
        printf("Leitura duplicada\n");
        return 0;
    }

    leituras[num_leituras].sensor = sensor;
    leituras[num_leituras].instante = instante;
    leituras[num_leituras].valor = valor;
    leituras[num_leituras].temp = temp;
    num_leituras++;

    printf("%.2f\n", temp);
    return 0;
}

void ler_leituras(void) {
    char linha[TAM_LINHA];
    int fim = 0;

    while (!fim && num_leituras < MAX_LEITURAS && fgets(linha, TAM_LINHA, stdin) != NULL) {
        fim = tratar_linha(linha);
    }
}

void mostrar_leituras(void) {
    int i;
    printf("Leituras registadas (sensor instante: valor -> temperatura):\n");
    for (i = 0; i < num_leituras; i++) {
        printf("%s %d: %3d -> %6.2f\n", sensores[leituras[i].sensor].id,
               leituras[i].instante, leituras[i].valor, leituras[i].temp);
    }
}

void mostrar_estatisticas_sensor(int s) {
    int i, n = 0;
    double soma = 0, soma_quadrados = 0, media, desvio;
    double min = 0, max = 0;
    int inst_min = 0, inst_max = 0;

    for (i = 0; i < num_leituras; i++) {
        if (leituras[i].sensor == s) {
            if (n == 0 || leituras[i].temp < min) {
                min = leituras[i].temp;
                inst_min = leituras[i].instante;
            }
            if (n == 0 || leituras[i].temp > max) {
                max = leituras[i].temp;
                inst_max = leituras[i].instante;
            }
            soma += leituras[i].temp;
            n++;
        }
    }

    if (n == 0) {
        return;                
    }

    media = soma / n;
    for (i = 0; i < num_leituras; i++) {
        if (leituras[i].sensor == s) {
            soma_quadrados += (leituras[i].temp - media) * (leituras[i].temp - media);
        }
    }
    desvio = sqrt(soma_quadrados / n);

    printf("Sensor %s\n", sensores[s].id);
    printf("Número de valores lidos: %d\n", n);
    printf("Temperatura mínima:%10.2f", min);
    if (MOSTRAR_INSTANTES) {
        printf("  (instante %d)", inst_min);
    }
    printf("\n");
    printf("Temperatura máxima:%10.2f", max);
    if (MOSTRAR_INSTANTES) {
        printf("  (instante %d)", inst_max);
    }
    printf("\n");
    printf("Temperatura média:%11.2f\n", media);
    printf("Desvio-padrão:%15.2f\n", desvio);
}

void mostrar_estatisticas(void) {
    int s;
    for (s = 0; s < NUM_SENSORES; s++) {
        mostrar_estatisticas_sensor(s);
    }
}

int main(void) {
    ler_leituras();
    mostrar_leituras();
    mostrar_estatisticas();
    return 0;
}