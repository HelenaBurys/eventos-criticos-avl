# Sistema de Gerenciamento de Eventos Críticos - Cidade Inteligente

## Descrição
Sistema que monitora eventos críticos urbanos (acidentes, alagamentos, incêndios, etc.) 
utilizando uma Árvore AVL para garantir operações eficientes de inserção, busca e remoção.

## Funcionalidades
- Cadastro de eventos com ID automático
- Busca por ID
- Remoção de eventos resolvidos
- Consultas por severidade, região e intervalo de ID
- Atualização de status e severidade
- Métricas da árvore (altura, balanceamento, rotações)

## Estrutura de Dados
Árvore AVL auto-balanceada ordenada por ID do evento.

## Compilação
```bash
# Windows (PowerShell/CMD)
gcc -Wall -Wextra -std=c99 -o eventos.exe eventos_criticos.c

# Linux/macOS
gcc -Wall -Wextra -std=c99 -o eventos eventos_criticos.c