/*
 * Atividade 5 - Simulador de algoritmos de escalonamento
 *
 * Le os processos da entrada padrao (stdin), um por linha, no formato:
 *     data_de_criacao  duracao  prioridade
 * e simula o escalonamento com 6 algoritmos:
 *     1. FCFS (First Come, First Served)
 *     2. SJF (Shortest Job First)
 *     3. Prioridade sem preempcao
 *     4. Prioridade com preempcao por prioridade
 *     5. Round-Robin (quantum = 2), sem prioridade
 *     6. Round-Robin com prioridade e envelhecimento (quantum = 2, alfa = 1)
 *
 * Para cada algoritmo mostra: tempo medio de vida, tempo medio de espera,
 * numero de trocas de contexto e o diagrama de tempo.
 *
 * Compilar: gcc -Wall -o escalonador escalonador.c
 * Rodar:    escalonador < entrada.txt
 */

#include <stdio.h>
#include <string.h>

#define MAX_PROC 100
#define QUANTUM  2
#define ALFA     1

// estados possiveis de uma tarefa
#define NOVA       0   // ainda nao foi criada (data de criacao no futuro)
#define PRONTA     1   // esperando na fila de prontas
#define RODANDO    2   // usando o processador
#define TERMINADA  3   // ja acabou

// algoritmos
#define FCFS         0
#define SJF          1
#define PRIO_SEM     2
#define PRIO_COM     3
#define RR           4
#define RR_ENVELHE   5

// dados de uma tarefa
typedef struct {
  int id;          // numero da tarefa (1, 2, 3...)
  int criacao;     // data de criacao
  int duracao;     // tempo total que precisa de processador
  int prio_est;    // prioridade estatica (maior numero = mais prioridade)
  int prio_din;    // prioridade dinamica (usada no envelhecimento)
  int estado;      // NOVA, PRONTA, RODANDO ou TERMINADA
  int executado;   // quanto tempo ja rodou no total
  int inicio;      // quando rodou pela primeira vez
  int fim;         // quando terminou
  int ordem;       // "senha" da fila: quem entrou antes na fila tem numero menor
} tarefa_t;

// processos lidos da entrada (nunca sao alterados)
static tarefa_t original[MAX_PROC];
static int n = 0;

// copia de trabalho usada em cada simulacao
static tarefa_t t[MAX_PROC];

// contador para dar a "senha" de quem entra na fila de prontas
static int senha;

// coloca a tarefa i na fila de prontas
static void entra_na_fila(int i) {
  t[i].estado = PRONTA;
  t[i].ordem = senha++;
}

// escolhe a proxima tarefa a rodar, de acordo com o algoritmo
// retorna o indice da tarefa ou -1 se nao tem ninguem pronto
static int escolhe(int alg) {
  int melhor = -1;

  for (int i = 0; i < n; i++) {
    if (t[i].estado != PRONTA)
      continue;
    if (melhor == -1) {
      melhor = i;
      continue;
    }

    int troca = 0;
    switch (alg) {
      case FCFS:
      case RR:
        // quem entrou primeiro na fila
        troca = t[i].ordem < t[melhor].ordem;
        break;
      case SJF:
        // o mais curto; empate: quem entrou primeiro na fila
        troca = t[i].duracao < t[melhor].duracao ||
               (t[i].duracao == t[melhor].duracao && t[i].ordem < t[melhor].ordem);
        break;
      case PRIO_SEM:
      case PRIO_COM:
        // maior prioridade estatica; empate: quem entrou primeiro na fila
        troca = t[i].prio_est > t[melhor].prio_est ||
               (t[i].prio_est == t[melhor].prio_est && t[i].ordem < t[melhor].ordem);
        break;
      case RR_ENVELHE:
        // maior prioridade dinamica; empate: quem entrou primeiro na fila
        troca = t[i].prio_din > t[melhor].prio_din ||
               (t[i].prio_din == t[melhor].prio_din && t[i].ordem < t[melhor].ordem);
        break;
    }
    if (troca)
      melhor = i;
  }
  return melhor;
}

// diz se existe alguma tarefa pronta com prioridade MAIOR que a da tarefa
// que esta rodando (usado na prioridade com preempcao)
static int tem_prioridade_maior(int rodando) {
  for (int i = 0; i < n; i++)
    if (t[i].estado == PRONTA && t[i].prio_est > t[rodando].prio_est)
      return 1;
  return 0;
}

static void simula(int alg, const char *nome) {
  int relogio = 0;        // tempo atual (em segundos)
  int rodando = -1;       // tarefa no processador (-1 = processador livre)
  int ultima = -1;        // ultima tarefa que usou o processador
  int quantum_usado = 0;  // quanto a tarefa atual ja usou do quantum
  int terminadas = 0;
  int trocas = 0;

  // comeca tudo do zero a partir dos dados originais
  memcpy(t, original, sizeof(t));
  for (int i = 0; i < n; i++) {
    t[i].estado = NOVA;
    t[i].executado = 0;
    t[i].prio_din = t[i].prio_est;
    t[i].inicio = -1;
    t[i].fim = -1;
  }
  senha = 0;

  printf("==================================================\n");
  printf("%s\n", nome);
  printf("==================================================\n");

  // cabecalho do diagrama de tempo
  printf("tempo ");
  for (int i = 0; i < n; i++)
    printf(" P%-2d", t[i].id);
  printf("\n");

  while (terminadas < n) {
    // 1. ve se a tarefa que estava rodando terminou ou acabou o quantum
    //    (mesma ordem do pseudo-codigo do enunciado)
    if (rodando != -1) {
      if (t[rodando].executado == t[rodando].duracao) {
        t[rodando].estado = TERMINADA;
        t[rodando].fim = relogio;
        terminadas++;
        rodando = -1;
      } else if ((alg == RR || alg == RR_ENVELHE) && quantum_usado >= QUANTUM) {
        // volta para o fim da fila de prontas
        entra_na_fila(rodando);
        rodando = -1;
      }
    }

    // 2. tarefas criadas agora entram na fila de prontas
    //    (na ordem da entrada, quando chegam juntas)
    for (int i = 0; i < n; i++)
      if (t[i].estado == NOVA && t[i].criacao == relogio)
        entra_na_fila(i);

    // 3. prioridade com preempcao: se chegou alguem com prioridade MAIOR
    //    que a da tarefa rodando, ela perde o processador
    if (rodando != -1 && alg == PRIO_COM && tem_prioridade_maior(rodando)) {
      entra_na_fila(rodando);
      rodando = -1;
    }

    if (terminadas == n)
      break;

    // 4. se o processador esta livre, escolhe a proxima tarefa
    if (rodando == -1) {
      rodando = escolhe(alg);
      if (rodando != -1) {
        t[rodando].estado = RODANDO;
        quantum_usado = 0;
        if (t[rodando].inicio == -1)
          t[rodando].inicio = relogio;

        // conta troca de contexto quando o processador passa de uma
        // tarefa para OUTRA tarefa
        if (ultima != -1 && ultima != rodando)
          trocas++;
        ultima = rodando;

        // envelhecimento: a cada quantum, quem ficou esperando na fila
        // ganha +ALFA de prioridade e quem foi escolhido volta para a
        // sua prioridade estatica
        if (alg == RR_ENVELHE) {
          for (int i = 0; i < n; i++)
            if (t[i].estado == PRONTA)
              t[i].prio_din += ALFA;
          t[rodando].prio_din = t[rodando].prio_est;
        }
      }
    }

    // 5. imprime a linha deste segundo no diagrama
    printf("%2d-%2d ", relogio, relogio + 1);
    for (int i = 0; i < n; i++) {
      if (i == rodando)
        printf(" ## ");
      else if (t[i].estado == PRONTA)
        printf(" -- ");
      else
        printf("    ");
    }
    printf("\n");

    // 6. passa um segundo
    if (rodando != -1) {
      t[rodando].executado++;
      quantum_usado++;
    }
    relogio++;
  }

  // calcula as medias
  double soma_vida = 0, soma_espera = 0;
  for (int i = 0; i < n; i++) {
    int vida = t[i].fim - t[i].criacao;      // tempo de vida (turnaround)
    int espera = vida - t[i].duracao;         // tempo na fila de prontas
    soma_vida += vida;
    soma_espera += espera;
  }

  printf("\n");
  printf("Tempo medio de vida:   %.2f s\n", soma_vida / n);
  printf("Tempo medio de espera: %.2f s\n", soma_espera / n);
  printf("Trocas de contexto:    %d\n", trocas);
  printf("\n");
}

int main() {
  int c, d, p;

  // le os processos ate acabar a entrada
  while (n < MAX_PROC && scanf("%d %d %d", &c, &d, &p) == 3) {
    original[n].id = n + 1;
    original[n].criacao = c;
    original[n].duracao = d;
    original[n].prio_est = p;
    n++;
  }

  if (n == 0) {
    printf("Nenhum processo lido da entrada.\n");
    return 1;
  }

  simula(FCFS,       "FCFS (First Come, First Served)");
  simula(SJF,        "SJF (Shortest Job First)");
  simula(PRIO_SEM,   "Prioridade sem preempcao");
  simula(PRIO_COM,   "Prioridade com preempcao por prioridade");
  simula(RR,         "Round-Robin (quantum = 2), sem prioridade");
  simula(RR_ENVELHE, "Round-Robin com prioridade e envelhecimento (quantum = 2, alfa = 1)");

  return 0;
}
