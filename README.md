# Robô seguidor de linha – Robótica UTP 2026

Códigos Arduino do robô seguidor de linha da disciplina de Projeto Interdisciplinar de Robótica, Universidade Tuiuti do Paraná (UTP), 2026. Professora: Tatyane Moura.

## Pastas

| Arquivo | O que faz | Autoria |
|---|---|---|
| `robo-vermelho/sketch_aug241.ino` | Código base e de testes de mesa do robô vermelho: segue a linha com 3 sensores e ponte H L298N, tem modo manual e registro no monitor serial | Teste inicial por teclado: Jonathan. Sensores, lógica de seguir linha e tecla L: Otávio de Oliveira Batista |
| `robo-preto/Rob_P_Def.cpp` | Código final do robô preto | Nicolas Siqueira Damasio dos Santos (Nicolau), na unificação do projeto |
| `robo-preto/Rob_P_Teste.cpp` | Teste manual dos motores 4x4 por comandos no serial | Equipe do robô preto |
| `robo-preto/Rob_P_TestDesvObj.cpp` | Teste de desvio de obstáculo com sensor ultrassônico (TRIG 11, ECHO 12) | Equipe do robô preto |
| `robo-preto/Rob_P_Valid.cpp` | Liga os motores para a frente sem parar, para validar a montagem | Equipe do robô preto |

## Como usar o código do robô vermelho

Abra o monitor serial em 9600 baud e use as teclas:

- `W`: anda para a frente (modo manual)
- `S`: anda para trás (modo manual)
- `Q`: para os motores (modo manual)
- `L`: liga o modo de seguir linha

A variável `modo` define o modo inicial: `'l'` segue a linha e `'m'` começa no manual. A flag `LINHA_EM_HIGH` inverte a leitura dos sensores e as constantes `VEL_*` ajustam as velocidades.

## Cuidado com a alimentação

Nunca ligue a placa no USB do computador e nas baterias ao mesmo tempo. Meça a tensão com um multímetro antes de conectar. Foi assim que a equipe perdeu um Arduino, uma ponte H e um notebook.
