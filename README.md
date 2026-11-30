# Racha-Cuca
Projeto Racha Cuca em C++

Autor: Thomás R. Babos

Sobre o Projeto
Criado em C++, tem a proposta de aprendizado, o tabuleiro é montado a partir de uma imagem PPM em tamanho de N * N, N = 2 a 6.

Ambiente de desenvolvimento:
- Linux(Fedora 45)
- Vscode
- Compilador G++
- Imagem no formato PPM P3 ou P6

Executar:
- ctrl + shift + b
- No terminal:
  ./Racha_Cuca

Digite um tamanho de tabuleiro entre 2 e 6. Quando solicitado o caminho da imagem, pressione Enter para usar a imagem padrão ou informe outro arquivo PPM.

Como Jogar:
 - Menu inicial
1- iniciar uma partida
2- mostrar a solução passo a passo
3- importar uma partida salva

Durante uma partida:
_ Digite o número de uma peça para tentar movê-la para o espaço vazio.
_ 0 — desfazer a jogada.
_ -1 — refazer; se houver mais de um ramo, escolha um dos caminhos listados.
_ -2 — reproduzir o caminho até um nó escolhido.
_ -3 — sair da partida.
_ -4 — exportar a partida.

Objetivo do jogo:
Montar a imagem, ela vem embaralhada e voçê tem que ir modificando ela ate achar sua versão resolvida.


