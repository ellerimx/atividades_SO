# Atividade 5 - Algoritmos de Escalonamento

Simulador dos algoritmos FCFS, SJF, prioridade (com e sem preempção) e Round-Robin (com e sem envelhecimento).

A entrada fica no `entrada.txt`: cada linha é um processo no formato `criacao duracao prioridade`.

## Como rodar

Primeiro compila (precisa do gcc):

```
gcc -Wall -o escalonador escalonador.c
```

Depois roda passando o arquivo de entrada:

**cmd:**
```
escalonador < entrada.txt
```

**Git Bash:**
```
./escalonador < entrada.txt
```

**Terminal do VS Code (PowerShell):**
```
Get-Content entrada.txt | .\escalonador
```
