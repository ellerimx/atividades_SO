#include <stdio.h>
#include "memory.h"

// tamanho total da heap: 64 MB
#define HEAP_SIZE 64*1024*1024
// numero maximo de blocos que a tabela consegue controlar
#define MAX_BLOCKS 100000

#define LIVRE   0
#define ALOCADO 1

// a heap em si (alinhada em 16 bytes)
static char heap[HEAP_SIZE] __attribute__((aligned(16)));

// descritor de um bloco
typedef struct {
  char *inicio;   // endereco inicial do bloco
  int   tamanho;  // tamanho em bytes
  int   estado;   // LIVRE ou ALOCADO
  int   prev;     // numero do vizinho da esquerda
  int   next;     // numero do vizinho da direita
  int   em_uso;   // 1 se esse descritor esta sendo usado
} bloco_t;

static bloco_t blocos[MAX_BLOCKS];
static int primeiro;  // bloco que comeca no inicio da heap

// procura um descritor vazio na tabela
static int novo_descritor() {
  for (int i = 0; i < MAX_BLOCKS; i++)
    if (!blocos[i].em_uso)
      return i;
  return -1;
}

// junta o bloco b com o vizinho da direita (os dois livres)
static void funde_com_direita(int b) {
  int d = blocos[b].next;
  blocos[b].tamanho += blocos[d].tamanho;
  blocos[b].next = blocos[d].next;
  blocos[blocos[d].next].prev = b;
  blocos[d].em_uso = 0;
}

void mem_init() {
  for (int i = 0; i < MAX_BLOCKS; i++)
    blocos[i].em_uso = 0;

  // no comeco a heap inteira e um bloco livre so
  blocos[0].inicio  = heap;
  blocos[0].tamanho = HEAP_SIZE;
  blocos[0].estado  = LIVRE;
  blocos[0].prev    = 0;
  blocos[0].next    = 0;
  blocos[0].em_uso  = 1;
  primeiro = 0;
}

void *mem_alloc(int size) {
  if (size <= 0)
    return NULL;

  // 1. ajusta o tamanho para multiplo de 16
  size = ((size - 1) | 0x00000F) + 1;

  // 2. first-fit: percorre os blocos na ordem dos enderecos
  int b = primeiro;
  do {
    if (blocos[b].estado == LIVRE && blocos[b].tamanho >= size)
      break;
    b = blocos[b].next;
  } while (b != primeiro);

  // 3. nao achou nenhum bloco livre grande o suficiente
  if (blocos[b].estado != LIVRE || blocos[b].tamanho < size)
    return NULL;

  // 4. se sobrou espaco, cria um bloco livre com o excedente
  if (blocos[b].tamanho > size) {
    int n = novo_descritor();
    if (n < 0)
      return NULL;  // tabela de descritores cheia
    blocos[n].inicio  = blocos[b].inicio + size;
    blocos[n].tamanho = blocos[b].tamanho - size;
    blocos[n].estado  = LIVRE;
    blocos[n].em_uso  = 1;
    // encaixa o novo bloco entre b e o vizinho da direita
    blocos[n].prev = b;
    blocos[n].next = blocos[b].next;
    blocos[blocos[b].next].prev = n;
    blocos[b].next = n;
    blocos[b].tamanho = size;
  }

  // 5. marca como ocupado e 6. devolve o endereco
  blocos[b].estado = ALOCADO;
  return blocos[b].inicio;
}

int mem_free(void *addr) {
  if (addr == NULL)
    return -1;

  // 1. procura o bloco que comeca nesse endereco
  int b = primeiro;
  do {
    if (blocos[b].inicio == (char *) addr)
      break;
    b = blocos[b].next;
  } while (b != primeiro);

  // 2. nao achou
  if (blocos[b].inicio != (char *) addr)
    return -1;

  // 3. ja estava livre
  if (blocos[b].estado == LIVRE)
    return -1;

  // 4. marca como livre
  blocos[b].estado = LIVRE;

  // 6. se o vizinho da direita esta livre, junta
  //    (o "!= primeiro" evita juntar o ultimo bloco com o primeiro)
  int d = blocos[b].next;
  if (d != primeiro && blocos[d].estado == LIVRE)
    funde_com_direita(b);

  // 5. se o vizinho da esquerda esta livre, junta
  if (b != primeiro) {
    int e = blocos[b].prev;
    if (blocos[e].estado == LIVRE)
      funde_com_direita(e);
  }

  return 0;
}

int mem_avail() {
  int total = 0;
  int b = primeiro;
  do {
    if (blocos[b].estado == LIVRE)
      total += blocos[b].tamanho;
    b = blocos[b].next;
  } while (b != primeiro);
  return total;
}

void mem_report() {
  long aloc = 0, livre = 0;
  int n_aloc = 0, n_livre = 0;

  // primeiro conta tudo para a linha de resumo
  int b = primeiro;
  do {
    if (blocos[b].estado == ALOCADO) { aloc  += blocos[b].tamanho; n_aloc++; }
    else                             { livre += blocos[b].tamanho; n_livre++; }
    b = blocos[b].next;
  } while (b != primeiro);

  printf("heap: %ld KB allocated (%d blocks), %ld KB free (%d blocks)\n",
         aloc / 1024, n_aloc, livre / 1024, n_livre);

  // depois imprime bloco por bloco
  b = primeiro;
  do {
    printf("heap: block %d: %p - %p %s prev %d next %d size %d\n",
           b,
           (void *) blocos[b].inicio,
           (void *) (blocos[b].inicio + blocos[b].tamanho - 1),
           blocos[b].estado == ALOCADO ? "aloc" : "FREE",
           blocos[b].prev, blocos[b].next, blocos[b].tamanho);
    b = blocos[b].next;
  } while (b != primeiro);
}
