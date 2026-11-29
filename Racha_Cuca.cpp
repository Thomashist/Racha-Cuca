#include <iostream> //biblioteca para entrada e saida de dados
#include <vector> //biblioteca para utilizar vetores
#include <utility> //biblioteca para utilizar swap
#include <cstdlib> //biblioteca para utilizar rand

using namespace std;

int main(){
 //variavel para armazenar o tamanho do tabuleiro
 int N = 0;

 //solicitar ao usuario o tamanho do tabuleiro, que deve ser entre 2 e 6
 do{
   //solicitar ao usuario o tamanho do tabuleiro
    cout << "Digite o tamanho do tabuleiro (N): ";
    cin >> N;

    //verificar se o valor digitado é valido
    if(N < 2 || N > 6){
       cout << "Numero invalido, digite um valor entre 2 e 6." << endl;
    }
    //verificar se o valor digitado é valido
   }while(N < 2 || N > 6);
 //criar o tabuleiro
 vector<vector<int>> tabuleiro(N, vector<int>(N));
 //preencher o tabuleiro
 for(int i=0; i < N; i++){
    for(int j=0; j < N; j++){
      //preencher o tabuleiro com os valores de 1 a N*N-1 e o ultimo valor com 0
      if(i==N-1 && j==N-1){
         //ultimo valor do tabuleiro é 0
        tabuleiro[i][j] = 0;
        //tabuleiro[i][j] = (i*N) + j + 1;
      }else{
         //preencher o tabuleiro com os valores de 1 a N*N-1
        tabuleiro[i][j] = (i*N) + j + 1;
      }
    }
 }
 //variaveis para armazenar a posicao da peça vazia
 int linhaVazia = -1;
 int colunaVazia = -1;
 //encontrar a posicao da peça vazia
 for(int i=0; i < N; i++){
    for(int j=0; j < N; j++){
      if(tabuleiro[i][j] == 0){
        linhaVazia = i;
        colunaVazia = j;
      }
    }
 }
 //variaveis para armazenar a posicao da peça candidata a ser trocada com a peça vazia
 int linhaCandidata = 0;
 int colunaCandidata = 0;
 //embaralhar o tabuleiro trocando a peça vazia com uma peça aleatoria
 for(int i = 0; i < N; i++){
  for(int j = 0; j < N; j++){
    //variavel para verificar se o movimento é valido
    bool movimentoValido = false;
    do{
    //gerar uma posicao aleatoria para a peça candidata
    linhaCandidata = rand() % N;
    colunaCandidata = rand() % N;
    //verificar se a peça candidata está ao lado da peça vazia
    if(linhaCandidata == linhaVazia && colunaCandidata == colunaVazia - 1){
        //peça a esquerda da vazia
        movimentoValido = true;
    }else if(linhaCandidata == linhaVazia && colunaCandidata == colunaVazia + 1){
        //peça a direita da vazia
        movimentoValido = true;
    }else if(linhaCandidata == linhaVazia - 1 && colunaCandidata == colunaVazia){
        //peça acima da vazia
        movimentoValido = true;
    }else if(linhaCandidata == linhaVazia + 1 && colunaCandidata == colunaVazia){
        //peça abaixo da vazia
        movimentoValido = true;
    }
    }while(!movimentoValido);
    //trocar a peça candidata com a peça vazia
    swap(tabuleiro[linhaCandidata][colunaCandidata], tabuleiro[linhaVazia][colunaVazia]);
    //atualizar a posicao da peça vazia
    linhaVazia = linhaCandidata;
    colunaVazia = colunaCandidata;
    }
 }

 //imprimir o tabuleiro
 for(int i=0; i < N; i++){
    for(int j=0; j < N; j++){
      //imprimir o tabuleiro, se o valor for 0 imprimir espaço em branco
      if(tabuleiro[i][j] == 0){
         //imprimir espaço em branco
        cout<< "  ";
      }else{
         //imprimir o valor do tabuleiro
        cout<< tabuleiro[i][j] << " ";
      }
    }
    //passa para a proxima linha do tabuleiro
    cout<< "\n";
  }
  //solicitar ao usuario o valor que deseja buscar no tabuleiro
 int M = 0;
 cout << "Digite o valor que deseja buscar no tabuleiro: ";
 cin >> M;
 //variaveis para armazenar a posicao da peça escolhida pelo usuario
 int linhaPeca = -1;
 int colunaPeca = -1;

 for(int i=0; i < N; i++){
    for(int j=0; j < N; j++){
      //verificar se o valor digitado pelo usuario é igual ao valor do tabuleiro
      if(tabuleiro[i][j] == M){
         //armazenar a posicao da peça escolhida pelo usuario
         linhaPeca = i;
         colunaPeca = j;
         cout << "Valor encontrado na posicao: (" << linhaPeca << ", " << colunaPeca << ")" << endl;
      }
   }
 }
 //verificar se o valor digitado pelo usuario é valido
 if(M < 1 || M >N * N - 1){
     cout << "Escolha uma peca entre 1 e "<< N * N -1 << "." << endl;
 }
 //verificar se o valor digitado pelo usuario não foi encontrado no tabuleiro
 if(linhaPeca == -1 || colunaPeca == -1){
         cout << "Valor nao encontrado no tabuleiro." << endl;
 }
 //variaveis para armazenar a posicao da peça vazia
 linhaVazia = -1;
 colunaVazia = -1;
 bool movimentoValido = false;

 //verificar se a peça escolhida pelo usuario está ao lado da peça vazia
 for(int i = 0; i< N; i++){
  for(int j = 0; j < N; j++){
    if(tabuleiro[i][j] == 0){
      linhaVazia = i;
      colunaVazia = j;
      if(linhaPeca == linhaVazia && colunaPeca == colunaVazia - 1){
        //peça a esquerda da vazia
        cout << "A peca escolhida esta a esquerda da peca vazia." << endl;
        movimentoValido = true;
      }else if(linhaPeca == linhaVazia && colunaPeca == colunaVazia + 1){
        //peça a direita da vazia
        cout << "A peca escolhida esta a direita da peca vazia." << endl;
        movimentoValido = true;
      }else if(linhaPeca == linhaVazia - 1 && colunaPeca == colunaVazia){
        //peça acima da vazia
        cout << "A peca escolhida esta acima da peca vazia." << endl;
        movimentoValido = true;
      }else if(linhaPeca == linhaVazia + 1 && colunaPeca == colunaVazia){
        //peça abaixo da vazia
        cout << "A peca escolhida esta abaixo da peca vazia." << endl;
        movimentoValido = true;
      }
    }
  }
 }
 //verificar se o movimento é valido
 if(movimentoValido){
    //trocar a peça escolhida pelo usuario com a peça vazia
    swap(tabuleiro[linhaPeca][colunaPeca], tabuleiro[linhaVazia][colunaVazia]);
 }else{
    cout << "Movimento invalido." << endl;
 }
 //imprimir o tabuleiro atualizado
 for(int i=0; i < N; i++){
    for(int j=0; j < N; j++){
      //imprimir o tabuleiro, se o valor for 0 imprimir espaço em branco
      if(tabuleiro[i][j] == 0){
         //imprimir espaço em branco
        cout<< "  ";
      }else{
         //imprimir o valor do tabuleiro
        cout<< tabuleiro[i][j] << " ";
      }
    }
    //passa para a proxima linha do tabuleiro
    cout<< "\n";
  }

 return 0;
}