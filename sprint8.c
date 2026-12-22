#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

#define MAX_LEITURAS 20
#define TAM_LINHA 200
#define MAX_SENSORES 10
#define FICHEIRO_SENSORES_DEFEITO "sensores.csv"
#define MOSTRAR_INSTANTES 1

struct Sensor {
    char id[10];
    double ganho;
    double desvio;
    double temp_min;
    double temp_max;
};

struct Leitura {
    int sensor;
    int instante;
    int valor;
    double temp;
};

struct Sensor sensores[MAX_SENSORES];
int num_sensores = 0;

struct Leitura leituras[MAX_LEITURAS];
int num_leituras = 0;
int leituras_contadas = 0;

int carregar_sensores(const char *nome_ficheiro) {
    FILE *f = fopen(nome_ficheiro, "r");
    char linha[TAM_LINHA];
    char id[10];
    char extra;
    struct Sensor s;
    int n, i, duplicado;
    const char *cabecalho = "Nome,ganho,desvio,tMin,tMax";

    if (f == NULL) {
        fprintf(stderr, "Erro: não foi possível abrir '%s'\n", nome_ficheiro);
        return -1;
    }

    if (fgets(linha, sizeof(linha), f) == NULL ||
        strncmp(linha, cabecalho, strlen(cabecalho)) != 0 ||
        (linha[strlen(cabecalho)] != '\n' &&
         linha[strlen(cabecalho)] != '\r' &&
         linha[strlen(cabecalho)] != '\0')) {
        fprintf(stderr, "Erro: cabeçalho inválido ou ficheiro vazio\n");
        fclose(f);
        return -1;
    }

    while (fgets(linha, sizeof(linha), f) != NULL &&
           num_sensores < MAX_SENSORES) {

        n = sscanf(linha, "%9[^,],%lf,%lf,%lf,%lf %c",
                   id, &s.ganho, &s.desvio,
                   &s.temp_min, &s.temp_max, &extra);

        if (n == EOF || n == 0) {
            continue;
        }

        if (n != 5 || s.temp_min > s.temp_max) {
            fprintf(stderr, "Configuração inválida: %s", linha);
            continue;
        }

        duplicado = 0;
        for (i = 0; i < num_sensores; i++) {
            if (strcmp(sensores[i].id, id) == 0) {
                duplicado = 1;
                break;
            }
        }

        if (duplicado) {
            fprintf(stderr, "Sensor repetido na configuração: %s\n", id);
            continue;
        }

        strcpy(s.id, id);
        sensores[num_sensores] = s;
        num_sensores++;
    }

    fclose(f);

    if (num_sensores == 0) {
        fprintf(stderr, "Erro: não existem sensores válidos\n");
        return -1;
    }

    return num_sensores;
}

int procurar_sensor(const char *id) {
    int i;

    for (i = 0; i < num_sensores; i++) {
        if (strcmp(sensores[i].id, id) == 0) {
            return i;
        }
    }

    return -1;
}

int e_inteiro(const char *texto) {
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
    return sensores[sensor].ganho * valor / 1023.0 + sensores[sensor].desvio;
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

int tratar_linha(char *linha, int csv) {
    char t1[TAM_LINHA], t2[TAM_LINHA], t3[TAM_LINHA];
    char extra;
    int n, sensor, instante, valor;
    double temp;

    if (linha[0] == '\n' || linha[0] == '\r' || linha[0] == '\0') {
        return 0;
    }

    if (strncmp(linha, "FIM", 3) == 0 &&
        (linha[3] == '\n' || linha[3] == '\r' || linha[3] == '\0')) {
        return 1;
    }

    if (csv) {
        n = sscanf(linha, " %199[^,],%199[^,],%199[^,\r\n] %c",
                   t1, t2, t3, &extra);
    } else {
        n = sscanf(linha, " %199s %199s %199s %c",
                   t1, t2, t3, &extra);
    }

    if (n < 1) {
        return 0;
    }

    sensor = procurar_sensor(t1);
    if (sensor == -1) {
        fprintf(stderr, "Sensor desconhecido\n");
        return 0;
    }

    if (n != 3 || !e_inteiro(t2) || !e_inteiro(t3)) {
        fprintf(stderr, "Linha inválida\n");
        return 0;
    }

    instante = atoi(t2);
    valor = atoi(t3);
    temp = calcular_temperatura(sensor, valor);

    if (valor < 0 || valor > 1023 ||
        temp < sensores[sensor].temp_min ||
        temp > sensores[sensor].temp_max) {
        leituras_contadas++;
        fprintf(stderr, "Valor fora da gama\n");
        return 0;
    }

    if (e_duplicada(sensor, instante)) {
        fprintf(stderr, "Leitura duplicada\n");
        return 0;
    }

    if (leituras_contadas >= MAX_LEITURAS || num_leituras >= MAX_LEITURAS) {
        return 0;
    }

    leituras[num_leituras].sensor = sensor;
    leituras[num_leituras].instante = instante;
    leituras[num_leituras].valor = valor;
    leituras[num_leituras].temp = temp;
    num_leituras++;
    leituras_contadas++;

    if (csv) {
        printf("[%s]: %.2f (t=%d)\n", sensores[sensor].id, temp, instante);
    } else {
        printf("%.2f\n", temp);
    }

    return 0;
}

void ler_leituras(FILE *f, int csv) {
    char linha[TAM_LINHA];
    int fim = 0;

    while (!fim && leituras_contadas < MAX_LEITURAS &&
           fgets(linha, sizeof(linha), f) != NULL) {
        fim = tratar_linha(linha, csv);
    }
}

int ler_leituras_csv(FILE *f) {
    char linha[TAM_LINHA];
    const char *cabecalho = "sensor,instante,valor";

    if (fgets(linha, sizeof(linha), f) == NULL ||
        strncmp(linha, cabecalho, strlen(cabecalho)) != 0 ||
        (linha[strlen(cabecalho)] != '\n' &&
         linha[strlen(cabecalho)] != '\r' &&
         linha[strlen(cabecalho)] != '\0')) {
        fprintf(stderr, "Erro: ficheiro de dados vazio ou cabeçalho inválido\n");
        return -1;
    }

    ler_leituras(f, 1);
    return 0;
}

FILE *abrir_ficheiro_dados(void) {
    char nome[TAM_LINHA];
    FILE *f;

    while (1) {
        printf("Nome do ficheiro de dados: ");
        fflush(stdout);

        if (scanf("%199s", nome) != 1) {
            return NULL;
        }

        f = fopen(nome, "r");
        if (f != NULL) {
            return f;
        }

        fprintf(stderr, "Ficheiro não encontrado\n");
    }
}

void mostrar_leituras(void) {
    int i;

    printf("\nLeituras registadas (sensor instante: valor -> temperatura):\n");

    for (i = 0; i < num_leituras; i++) {
        printf("%s %d: %3d -> %6.2f\n",
               sensores[leituras[i].sensor].id,
               leituras[i].instante,
               leituras[i].valor,
               leituras[i].temp);
    }
}

void mostrar_estatisticas_sensor(int s) {
    int i, n = 0;
    double soma = 0.0, soma_quadrados = 0.0, media, desvio;
    double min = 0.0, max = 0.0;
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
            soma_quadrados += (leituras[i].temp - media) *
                              (leituras[i].temp - media);
        }
    }

    desvio = sqrt(soma_quadrados / n);

    printf("\nSensor %s\n", sensores[s].id);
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

    for (s = 0; s < num_sensores; s++) {
        mostrar_estatisticas_sensor(s);
    }
}

int main(int argc, char *argv[]) {
    const char *nome_sensores = FICHEIRO_SENSORES_DEFEITO;
    const char *nome_dados = NULL;
    FILE *f;

    if (carregar_sensores(nome_sensores) <= 0) {
        return 1;
    }

    printf("Introduza leituras pelo teclado (sensor instante valor; FIM para terminar):\n");
    ler_leituras(stdin, 0);

    if (argc > 1) {
        nome_dados = argv[1];
    }

    if (nome_dados != NULL) {
        f = fopen(nome_dados, "r");
    } else {
        f = NULL;
    }

    if (f == NULL) {
        f = abrir_ficheiro_dados();
    }

    if (f == NULL) {
        fprintf(stderr, "Erro: não foi possível obter o ficheiro de dados\n");
        mostrar_leituras();
        mostrar_estatisticas();
        return 1;
    }

    if (ler_leituras_csv(f) != 0) {
        fclose(f);
        return 1;
    }

    fclose(f);
    mostrar_leituras();
    mostrar_estatisticas();

    return 0;
}

