# Atividade 6 - Alocador de Memória

Implementação de um alocador de memória com o algoritmo **first-fit**, usando uma heap de 64 MB representada por um vetor estático.

## Arquivos

| Arquivo    | O que tem                                                                 |
|------------|---------------------------------------------------------------------------|
| `memory.h` | A "interface": só a lista das funções (`mem_init`, `mem_alloc`, `mem_free`, `mem_avail`, `mem_report`) |
| `memory.c` | A implementação de verdade das funções e a tabela de descritores de bloco |
| `teste.c`  | Um programa com `main()` que usa as funções para testar se tudo funciona   |

O `memory.c` não tem `main`, então ele sozinho não roda. Quem roda é o `teste.c`, que chama as funções do `memory.c`.

## Pré-requisito: ter o gcc instalado

Para ver se já tem, abra o terminal do VS Code (`Ctrl + '`) e digite:

```
gcc --version
```

Se aparecer a versão, pode pular para a próxima parte. Se der erro dizendo que o comando não foi encontrado, precisa instalar um compilador C. O jeito mais comum no Windows é pelo **MSYS2**:

1. Baixe e instale o MSYS2 em https://www.msys2.org
2. Abra o terminal "MSYS2 UCRT64" e rode:
   ```
   pacman -S mingw-w64-ucrt-x86_64-gcc
   ```
3. Adicione a pasta `C:\msys64\ucrt64\bin` na variável de ambiente **Path** do Windows (Pesquisar "variáveis de ambiente" no menu Iniciar > Variáveis de Ambiente > Path > Editar > Novo).
4. Feche e abra o VS Code de novo e teste `gcc --version` outra vez.

## Como compilar e rodar

No terminal do VS Code, dentro da pasta `atividade-6`:

**1. Compilar** (junta o `teste.c` com o `memory.c` e gera o executável `teste.exe`):

```
gcc -Wall -o teste teste.c memory.c
```

- `-Wall` liga os avisos do compilador (ajuda a achar erros)
- `-o teste` dá o nome `teste` para o executável
- `teste.c memory.c` são os arquivos que vão ser compilados juntos

Se não aparecer nada, deu certo (no C, silêncio é bom sinal).

**2. Rodar:**

```
.\teste
```

(No PowerShell precisa do `.\` na frente. No Git Bash ou Linux é `./teste`.)

## O que o teste faz

1. Inicia a heap com `mem_init()`
2. Aloca 4 blocos de 260, 20, 30 e 1 bytes (que viram 272, 32, 32 e 16, porque tudo é arredondado para múltiplo de 16)
3. Mostra o relatório com `mem_report()`
4. Libera um bloco, tenta liberar o mesmo bloco de novo (tem que dar `-1`) e libera o vizinho dele, para ver os dois livres se juntando (coalescência)
5. Libera o resto e tenta liberar um endereço inválido e `NULL` (os dois têm que dar `-1`)
6. Mostra que a heap voltou a ser um bloco livre só de 64 MB
7. Tenta alocar mais do que 64 MB (tem que voltar `NULL`)
8. Confere se o endereço devolvido é múltiplo de 16

## Exemplo de saída

```
heap: 0 KB allocated (4 blocks), 65535 KB free (1 blocks)
heap: block 0: 0x56238f7ff040 - 0x56238f7ff14f aloc prev 4 next 1 size 272
heap: block 1: 0x56238f7ff150 - 0x56238f7ff16f aloc prev 0 next 2 size 32
heap: block 2: 0x56238f7ff170 - 0x56238f7ff18f aloc prev 1 next 3 size 32
heap: block 3: 0x56238f7ff190 - 0x56238f7ff19f aloc prev 2 next 4 size 16
heap: block 4: 0x56238f7ff1a0 - 0x5623937ff03f FREE prev 3 next 0 size 67108512
free b=0
free b again=-1
free c=0
heap: 0 KB allocated (2 blocks), 65535 KB free (2 blocks)
heap: block 0: 0x56238f7ff040 - 0x56238f7ff14f aloc prev 4 next 1 size 272
heap: block 1: 0x56238f7ff150 - 0x56238f7ff18f FREE prev 0 next 3 size 64
heap: block 3: 0x56238f7ff190 - 0x56238f7ff19f aloc prev 1 next 4 size 16
heap: block 4: 0x56238f7ff1a0 - 0x5623937ff03f FREE prev 3 next 0 size 67108512
free a=0 free d=0 bad=-1 null=-1
heap: 0 KB allocated (0 blocks), 65536 KB free (1 blocks)
heap: block 0: 0x56238f7ff040 - 0x5623937ff03f FREE prev 0 next 0 size 67108864
avail=67108864
big=(nil)
x=0x56238f7ff040 multiplo de 16? 1
```

Observações sobre a saída:
- Os **endereços mudam** toda vez que o programa roda, isso é normal.
- No Windows, o `NULL` pode aparecer como `0000000000000000` em vez de `(nil)`.
- "0 KB allocated" aparece porque os blocos do teste somam menos de 1 KB (a divisão por 1024 arredonda para baixo).

## Usando o alocador em outro programa

Basta incluir o header e compilar junto com o `memory.c`:

```c
#include "memory.h"

int main() {
  mem_init();
  int *v = mem_alloc(10 * sizeof(int));
  v[0] = 42;
  mem_report();
  mem_free(v);
  return 0;
}
```

```
gcc -Wall -o meu_programa meu_programa.c memory.c
```
