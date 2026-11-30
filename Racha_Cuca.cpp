#include <iostream> //biblioteca para entrada e saida de dados
#include <vector> //biblioteca para utilizar vetores
#include <utility> //biblioteca para utilizar swap
#include <cstdlib> //biblioteca para utilizar rand
#include <ctime> //biblioteca para utilizar time
#include <fstream> //biblioteca para utilizar arquivos
#include <string> //biblioteca para utilizar string e to_string

using namespace std;

//função para verificar se o tabuleiro está resolvido
bool tabuleiroResolvido(const vector<vector<int>>& tabuleiro, int N){
  //variavel para armazenar o valor esperado na posição atual
  int valorEsperado = 1;
    //percorrer o tabuleiro e verificar se os valores estão na ordem correta
    for (int i = 0; i < N; ++i) {
        for (int j = 0; j < N; ++j) {
            if (i == N - 1 && j == N - 1) {
                // Última posição deve ser 0
                if (tabuleiro[i][j] != 0) {
                    // Se a última posição não for 0, o tabuleiro não está resolvido
                    return false;
                }
            } else {
                // Verificar se o valor na posição atual é o valor esperado
                if (tabuleiro[i][j] != valorEsperado) {
                    // Se o valor não for o esperado, o tabuleiro não está resolvido
                    return false;
                }
                // Incrementar o valor esperado para a próxima posição
                ++valorEsperado;
            }
        }
    }
    // Se todas as verificações passaram, o tabuleiro está resolvido
    return true;
}

//função para salvar o tabuleiro atual em um arquivo ppm
void salvarTabuleiro(const vector<vector<int>>& tabuleiro, int N,
                     const vector<vector<int>>& imgVermelho,
                     const vector<vector<int>>& imgVerde,
                     const vector<vector<int>>& imgAzul,
                     int largura, int altura, int valorMaximo, string nomeArquivo){
  //tamanho de cada peça em pixels
  int tamLargura = largura / N;
  int tamAltura = altura / N;

  //criar o arquivo de saida
  ofstream saida(nomeArquivo);

  //escrever o cabeçalho do ppm
  saida << "P3" << "\n";
  saida << tamLargura * N << " " << tamAltura * N << "\n";
  saida << valorMaximo << "\n";

  //percorrer todos os pixels da imagem de saida
  for(int y = 0; y < tamAltura * N; y++){
    for(int x = 0; x < tamLargura * N; x++){
      //descobrir em qual posicao do tabuleiro esse pixel esta
      int linhaTabuleiro = y / tamAltura;
      int colunaTabuleiro = x / tamLargura;
      //valor da peça que esta nessa posicao
      int valor = tabuleiro[linhaTabuleiro][colunaTabuleiro];

      //variaveis para armazenar a cor do pixel
      int vermelho, verde, azul;

      if(valor == 0){
        //peça vazia fica preta
        vermelho = 0;
        verde = 0;
        azul = 0;
      }else{
        //posicao onde essa peça fica na imagem original
        int linhaOriginal = (valor - 1) / N;
        int colunaOriginal = (valor - 1) % N;
        //posicao do pixel dentro da imagem original
        int yOriginal = linhaOriginal * tamAltura + (y % tamAltura);
        int xOriginal = colunaOriginal * tamLargura + (x % tamLargura);
        //copiar a cor do pixel original
        vermelho = imgVermelho[yOriginal][xOriginal];
        verde = imgVerde[yOriginal][xOriginal];
        azul = imgAzul[yOriginal][xOriginal];
      }
      //escrever o pixel no arquivo
      saida << vermelho << " " << verde << " " << azul << " ";
    }
    //passa para a proxima linha da imagem
    saida << "\n";
  }
  //fechar o arquivo
  saida.close();
}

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
      }else{
         //preencher o tabuleiro com os valores de 1 a N*N-1
        tabuleiro[i][j] = (i*N) + j + 1;
      }
    }
 }
 string formatoImagem;//formato da imagem
 int larguraImagem;//largura da imagem
 int alturaImagem;//altura da imagem
 int valorMaximo;//valor maximo da cor

 int vermelho, verde, azul;//variaveis para armazenar os valores das cores

 ifstream imagem("files/tucano_960x960.ppm");//abrir a imagem

 if (!imagem.is_open()) {//verificar se a imagem foi aberta com sucesso
    cout << "Nao foi possivel abrir a imagem." << endl;
    return 1;
 }

 imagem >> formatoImagem;//ler o formato da imagem
 imagem >> larguraImagem;//ler a largura da imagem
 imagem >> alturaImagem;//ler a altura da imagem
 imagem >> valorMaximo;//ler o valor maximo da cor

 cout << formatoImagem << endl;//imprimir o formato da imagem
 cout << larguraImagem << " " << alturaImagem << endl;//imprimir a largura e altura da imagem
 cout << valorMaximo << endl;//imprimir o valor maximo da cor

 //matrizes para armazenar as cores de cada pixel da imagem original
 vector<vector<int>> imgVermelho(alturaImagem, vector<int>(larguraImagem));
 vector<vector<int>> imgVerde(alturaImagem, vector<int>(larguraImagem));
 vector<vector<int>> imgAzul(alturaImagem, vector<int>(larguraImagem));

 //ler os pixels da imagem
 for(int y = 0; y < alturaImagem; y++){
    for(int x = 0; x < larguraImagem; x++){
      //ler as 3 cores do pixel
      imagem >> vermelho >> verde >> azul;
      //armazenar nas matrizes
      imgVermelho[y][x] = vermelho;
      imgVerde[y][x] = verde;
      imgAzul[y][x] = azul;
    }
 }
 //fechar a imagem
 imagem.close();

 //variaveis para armazenar a posicao da peça vazia
 int linhaVazia = -1;
 int colunaVazia = -1;
 //encontrar a posicao da peça vazia
 for(int i=0; i < N; i++){
    for(int j=0; j < N; j++){
      //verificar se o valor do tabuleiro é 0
      if(tabuleiro[i][j] == 0){
        //armazenar a posicao da peça vazia
        linhaVazia = i;
        colunaVazia = j;
      }
    }
  }
 //variaveis para armazenar a posicao da peça candidata a ser trocada com a peça vazia
 int linhaCandidata = 0;
 int colunaCandidata = 0;
 //iniciar o gerador de numeros aleatorios
 srand(time(nullptr));
 vector<int> movimentos;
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
    movimentos.push_back(tabuleiro[linhaCandidata][colunaCandidata]);
    swap(tabuleiro[linhaCandidata][colunaCandidata], tabuleiro[linhaVazia][colunaVazia]);
    //atualizar a posicao da peça vazia
    linhaVazia = linhaCandidata;
    colunaVazia = colunaCandidata;
    }
 }

 //salvar a imagem do tabuleiro embaralhado
 salvarTabuleiro(tabuleiro, N, imgVermelho, imgVerde, imgAzul, larguraImagem, alturaImagem, valorMaximo, "tabuleiro.ppm");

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

  int opcao = 0;

  cout << "Escolha uma opcao:" << endl;
  cout << "1 - Jogar" << endl;
  cout << "2 - Solucao passo a passo" << endl;
  cin >> opcao;
  switch(opcao){
    case 1:
      //opcao jogar
      //enquanto o tabuleiro não estiver resolvido, solicitar ao usuario a peça que deseja mover
      while(tabuleiroResolvido(tabuleiro, N) == false){
          //variavel para armazenar o valor que o usuario deseja buscar no tabuleiro
          int M = 0;
          cout << "Digite o valor que deseja buscar no tabuleiro: ";
          cin >> M;
          //verificar se o valor digitado pelo usuario é valido
          if(M < 1 || M >N * N - 1){
            cout << "Escolha uma peca entre 1 e "<< N * N -1 << "." << endl;
            //solicitar ao usuario para digitar um valor valido
            continue;
          }
          //variaveis para armazenar a posicao da peça escolhida pelo usuario
          int linhaPeca = -1;
          int colunaPeca = -1;

          //percorrer o tabuleiro e verificar se o valor digitado pelo usuario está presente no tabuleiro
          for(int i=0; i < N; i++){
              for(int j=0; j < N; j++){
                //verificar se o valor digitado pelo usuario é igual ao valor do tabuleiro
                if(tabuleiro[i][j] == M){
                  //armazenar a posicao da peça escolhida pelo usuario
                  linhaPeca = i;
                  colunaPeca = j;
                  //imprimir a posicao da peça escolhida pelo usuario
                  cout << "Valor encontrado na posicao: (" << linhaPeca << ", " << colunaPeca << ")" << endl;
                }
            }
          }
          //verificar se o valor digitado pelo usuario não foi encontrado no tabuleiro
          if(linhaPeca == -1 || colunaPeca == -1){
            cout << "Valor nao encontrado no tabuleiro." << endl;
            //solicitar ao usuario para digitar um valor valido
            continue;
          }
          //variaveis para armazenar a posicao da peça vazia
          linhaVazia = -1;
          colunaVazia = -1;
          //variavel para verificar se o movimento é valido
          bool movimentoValido = false;

          //verificar se a peça escolhida pelo usuario está ao lado da peça vazia
          for(int i = 0; i< N; i++){
            for(int j = 0; j < N; j++){
              if(tabuleiro[i][j] == 0){
                //armazenar a posicao da peça vazia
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
          //salvar a imagem do tabuleiro atualizado
          salvarTabuleiro(tabuleiro, N, imgVermelho, imgVerde, imgAzul, larguraImagem, alturaImagem, valorMaximo, "tabuleiro.ppm");
      }
    break;
    case 2:
      //opcao mostrar tabulheiro resolvido
      //percorrer o vetor de movimentos de trás para frente
      for (int i = static_cast<int>(movimentos.size()) - 1; i >= 0; --i) {
      // desfazer o movimento registrado em movimentos[i]
      int valor = movimentos[i];
        // encontrar a posição do valor no tabuleiro
        int linhaPeca = -1;
        int colunaPeca = -1;
        //percorrer o tabuleiro para encontrar a posição da peça com o valor
        for (int j = 0; j < N; ++j) {
            for (int k = 0; k < N; ++k) {
                if (tabuleiro[j][k] == valor) {
                    linhaPeca = j;
                    colunaPeca = k;
                    break;
                }
            }
            //verificar se a posição da peça foi encontrada
            if (linhaPeca != -1) break;
        }
        // encontrar a posição da peça vazia
        int linhaVazia = -1;
        int colunaVazia = -1;
        //percorrer o tabuleiro para encontrar a posição da peça vazia
        for (int j = 0; j < N; ++j) {
            for (int k = 0; k < N; ++k) {
                if (tabuleiro[j][k] == 0) {
                    linhaVazia = j;
                    colunaVazia = k;
                    break;
                }
            }
            //verificar se a posição da peça vazia foi encontrada
            if (linhaVazia != -1) break;
        }
        // trocar a peça com a peça vazia
        swap(tabuleiro[linhaPeca][colunaPeca], tabuleiro[linhaVazia][colunaVazia]);
        //salvar a imagem de cada passo da solucao
        salvarTabuleiro(tabuleiro, N, imgVermelho, imgVerde, imgAzul, larguraImagem, alturaImagem, valorMaximo, "passo_" + to_string(movimentos.size() - i) + ".ppm");
        //imprimir o tabuleiro resolvido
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
        cout << "\n";
      }
      cout << "Tabuleiro resolvido: " << endl;
    break;
    default:
      cout << "Opcao invalida." << endl;
      break;
  }

 //verificar se o tabuleiro está resolvido
 if(tabuleiroResolvido(tabuleiro, N)){
   //imprimir mensagem de vitória
   cout << "Parabens, voce venceu o jogo!" << endl;
 }

 return 0;
}