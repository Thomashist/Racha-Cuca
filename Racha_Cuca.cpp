#include <iostream> //biblioteca para entrada e saida de dados
#include <vector> //biblioteca para utilizar vetores
#include <utility> //biblioteca para utilizar pair e swap
#include <cstdlib> //biblioteca para utilizar rand e srand
#include <ctime> //biblioteca para utilizar time
#include <fstream> //biblioteca para utilizar ifstream e ofstream
#include <string> //biblioteca para utilizar string e to_string
#include <algorithm> //biblioteca para utilizar reverse
#include <limits> //biblioteca para utilizar numeric_limits
#include <thread> //biblioteca para utilizar sleep_for na animacao
#include <chrono> //biblioteca para utilizar milliseconds na animacao

using namespace std;

//constantes de identificacao do formato de exportacao
const string RC216_FORMATO = "RC216-L7";
const int RC216_VERIFICACAO = 2026;

//estrutura para representar um no da arvore de jogadas
struct No {
  int peca; //peca movida para chegar neste no (0 na raiz)
  int pai; //indice do no pai (-1 na raiz)
  vector<int> filhos; //indices dos nos filhos
};

//funcao para ler um numero inteiro com seguranca, sem travar se digitar letras
bool lerInteiroSeguro(const string& prompt, int& destino) {
  while (true) {
    //exibir a mensagem solicitando o numero
    cout << prompt;
    //verificar se a leitura do inteiro deu certo
    if (cin >> destino) {
      //limpar o restante da linha no buffer
      cin.ignore(numeric_limits<streamsize>::max(), '\n');
      return true;
    }
    //verificar se chegou ao fim da entrada (EOF)
    if (cin.eof()) {
      return false;
    }
    //avisar que a entrada foi invalida e limpar o estado de erro do cin
    cout << "Entrada invalida. Digite um numero inteiro." << endl;
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
  }
}

//funcao para verificar se o tabuleiro está resolvido
bool tabuleiroResolvido(const vector<vector<int>>& tabuleiro, int N) {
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

//funcao para ler uma imagem PPM (P3 ou P6) e guardar os canais R, G e B
bool lerPPM(const string& caminho, int& largura, int& altura, int& maxVal,
            vector<vector<int>>& R, vector<vector<int>>& G, vector<vector<int>>& B) {
  //abrir o arquivo em modo binario
  ifstream f(caminho, ios::binary);
  //verificar se o arquivo abriu corretamente
  if (!f.is_open()) {
    return false;
  }

  //ler o formato da imagem (P3 ou P6)
  string formato;
  f >> formato;
  //verificar se o formato e suportado
  if (formato != "P3" && formato != "P6") {
    return false;
  }

  //funcao auxiliar para ler numeros do cabecalho ignorando comentarios (#)
  auto lerInt = [&](int& v) -> bool {
    while (true) {
      //ignorar espacos em branco e quebras de linha
      f >> ws;
      //se encontrar comentario com '#', ler e descartar a linha inteira
      if (f.peek() == '#') {
        string lixo;
        getline(f, lixo);
      } else {
        break;
      }
    }
    return static_cast<bool>(f >> v);
  };

  //ler largura, altura e valor maximo da cor
  if (!lerInt(largura) || !lerInt(altura) || !lerInt(maxVal)) {
    return false;
  }
  //verificar se as dimensoes e o valor maximo sao validos
  if (largura <= 0 || altura <= 0 || maxVal <= 0 || maxVal > 65535) {
    return false;
  }

  //redimensionar as matrizes de vermelho, verde e azul
  R.assign(altura, vector<int>(largura));
  G = R;
  B = R;

  if (formato == "P3") {
    //ler os pixels em formato texto (R G B)
    for (int y = 0; y < altura; y++) {
      for (int x = 0; x < largura; x++) {
        if (!(f >> R[y][x] >> G[y][x] >> B[y][x])) {
          return false;
        }
        //verificar se cada cor esta dentro do intervalo permitido
        if (R[y][x] < 0 || R[y][x] > maxVal ||
            G[y][x] < 0 || G[y][x] > maxVal ||
            B[y][x] < 0 || B[y][x] > maxVal) {
          return false;
        }
      }
    }
  } else {
    //consumir a quebra de linha apos o valor maximo (suporta \n e \r\n)
    int ch = f.get();
    if (ch == '\r' && f.peek() == '\n') {
      f.get();
    }

    //definir se cada cor ocupa 1 byte ou 2 bytes
    int bytes = (maxVal < 256) ? 1 : 2;
    //funcao auxiliar para ler 1 ou 2 bytes e montar o valor inteiro
    auto lerByte = [&](int& v) {
      unsigned char a = static_cast<unsigned char>(f.get());
      if (bytes == 1) {
        v = a;
      } else {
        unsigned char b = static_cast<unsigned char>(f.get());
        v = (a << 8) | b;
      }
    };

    //ler todos os pixels binarios da imagem
    for (int y = 0; y < altura; y++) {
      for (int x = 0; x < largura; x++) {
        lerByte(R[y][x]);
        lerByte(G[y][x]);
        lerByte(B[y][x]);
      }
    }
    //verificar se nao houve falha de leitura durante os bytes
    if (!f) {
      return false;
    }
  }

  return true;
}

//funcao para calcular o inicio da faixa k ao dividir 'total' pixels em N partes
int inicioFaixa(int k, int total, int N) {
  return k * total / N;
}

//funcao para salvar o estado atual do tabuleiro como imagem PPM (P3)
bool salvarTabuleiro(const vector<vector<int>>& tabuleiro, int N,
                     const vector<vector<int>>& imgVermelho,
                     const vector<vector<int>>& imgVerde,
                     const vector<vector<int>>& imgAzul,
                     int largura, int altura, int valorMaximo, const string& nomeArquivo) {
  //mapear cada pixel y e x para sua respectiva linha e coluna no tabuleiro
  vector<int> linhaDe(altura), colunaDe(largura);
  for (int i = 0; i < N; i++) {
    for (int y = inicioFaixa(i, altura, N); y < inicioFaixa(i + 1, altura, N); y++) {
      linhaDe[y] = i;
    }
    for (int x = inicioFaixa(i, largura, N); x < inicioFaixa(i + 1, largura, N); x++) {
      colunaDe[x] = i;
    }
  }

  //abrir o arquivo de saida para gravacao
  ofstream saida(nomeArquivo);
  //verificar se o arquivo foi criado com sucesso
  if (!saida.is_open()) {
    cout << "Aviso: nao foi possivel abrir '" << nomeArquivo << "' para gravacao." << endl;
    return false;
  }

  //escrever o cabecalho do arquivo PPM
  saida << "P3\n";
  saida << largura << " " << altura << "\n";
  saida << valorMaximo << "\n";

  //montar e gravar cada pixel da imagem final
  for (int y = 0; y < altura; y++) {
    for (int x = 0; x < largura; x++) {
      int i = linhaDe[y];
      int j = colunaDe[x];
      int valor = tabuleiro[i][j];
      int vermelho, verde, azul;

      if (valor == 0) {
        //espaco vazio fica preto
        vermelho = 0;
        verde = 0;
        azul = 0;
      } else {
        //calcular a regiao original da peca na imagem fonte
        int ro = (valor - 1) / N;
        int co = (valor - 1) % N;
        int ch = inicioFaixa(i + 1, altura, N) - inicioFaixa(i, altura, N);
        int cw = inicioFaixa(j + 1, largura, N) - inicioFaixa(j, largura, N);
        int sh = inicioFaixa(ro + 1, altura, N) - inicioFaixa(ro, altura, N);
        int sw = inicioFaixa(co + 1, largura, N) - inicioFaixa(co, largura, N);
        int dy = y - inicioFaixa(i, altura, N);
        int dx = x - inicioFaixa(j, largura, N);
        int yOriginal = inicioFaixa(ro, altura, N) + dy * sh / ch;
        int xOriginal = inicioFaixa(co, largura, N) + dx * sw / cw;

        //copiar a cor correspondente da imagem original
        vermelho = imgVermelho[yOriginal][xOriginal];
        verde = imgVerde[yOriginal][xOriginal];
        azul = imgAzul[yOriginal][xOriginal];
      }

      saida << vermelho << " " << verde << " " << azul << " ";
    }
    //passa para a proxima linha da imagem
    saida << "\n";
  }

  //verificar se a gravacao ocorreu sem erros
  bool ok = static_cast<bool>(saida);
  saida.close();
  if (!ok) {
    cout << "Aviso: erro ao gravar '" << nomeArquivo << "'." << endl;
  }
  return ok;
}

//funcao para imprimir o tabuleiro no terminal
void imprimirTabuleiro(const vector<vector<int>>& tabuleiro, int N) {
  for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) {
      //se o valor for 0, imprimir espaco em branco
      if (tabuleiro[i][j] == 0) {
        cout << "   ";
      } else {
        if (tabuleiro[i][j] < 10) {
          cout << " ";
        }
        cout << tabuleiro[i][j] << " ";
      }
    }
    //passa para a proxima linha do tabuleiro
    cout << "\n";
  }
}

//funcao para mover uma peca se ela estiver ao lado do espaco vazio
bool moverPeca(vector<vector<int>>& tab, int N, int valor) {
  int lp = -1, cp = -1, lv = -1, cv = -1;
  //encontrar a posicao da peca escolhida e da peca vazia
  for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) {
      if (tab[i][j] == valor) {
        lp = i;
        cp = j;
      }
      if (tab[i][j] == 0) {
        lv = i;
        cv = j;
      }
    }
  }
  //verificar se ambos foram encontrados
  if (lp == -1 || lv == -1) {
    return false;
  }
  //verificar se a peca esta adjacente (acima, abaixo, esquerda ou direita) ao vazio
  if (abs(lp - lv) + abs(cp - cv) != 1) {
    return false;
  }
  //trocar a peca com o espaco vazio
  swap(tab[lp][cp], tab[lv][cv]);
  return true;
}

//funcao para registrar uma jogada na arvore ou navegar para um ramo ja existente
void registrarJogada(vector<No>& arv, int& atual, int peca) {
  //verificar se ja existe um filho com essa mesma peca movida
  for (int f : arv[atual].filhos) {
    if (arv[f].peca == peca) {
      atual = f;
      return;
    }
  }
  //criar um novo no filho e liga-lo ao no atual
  arv.push_back({peca, atual, {}});
  int novo = static_cast<int>(arv.size()) - 1;
  arv[atual].filhos.push_back(novo);
  atual = novo;
}

//funcao para desfazer a ultima jogada e voltar ao no pai
bool desfazer(vector<vector<int>>& tab, int N, vector<No>& arv, int& atual) {
  //verificar se ja esta na raiz
  if (arv[atual].pai == -1) {
    return false;
  }
  //mover a peca de volta para desfazer no tabuleiro
  moverPeca(tab, N, arv[atual].peca);
  //atualizar o no atual para o pai
  atual = arv[atual].pai;
  return true;
}

//funcao para refazer uma jogada seguindo para o filho escolhido
bool refazer(vector<vector<int>>& tab, int N, vector<No>& arv, int& atual, int k) {
  //verificar se o indice do filho e valido
  if (k < 0 || k >= static_cast<int>(arv[atual].filhos.size())) {
    return false;
  }
  //obter o indice do filho e aplicar o movimento no tabuleiro
  int filho = arv[atual].filhos[k];
  moverPeca(tab, N, arv[filho].peca);
  //atualizar o no atual para o filho
  atual = filho;
  return true;
}

//funcao para abrir a imagem no visualizador padrao do sistema
void abrirVisualizadorPPM(const string& arquivo) {
#ifdef _WIN32
  string cmd = "start \"\" \"" + arquivo + "\"";
#elif __APPLE__
  string cmd = "open \"" + arquivo + "\" >/dev/null 2>&1 &";
#else
  string cmd = "xdg-open \"" + arquivo + "\" >/dev/null 2>&1 &";
#endif
  int res = system(cmd.c_str());
  (void)res;
}

//funcao para animar o caminho da raiz ate o no 'fim'
void animarCaminho(const vector<vector<int>>& tabInicial, int N,
                   const vector<No>& arv, int fim,
                   const vector<vector<int>>& R, const vector<vector<int>>& G,
                   const vector<vector<int>>& B, int largura, int altura, int valorMaximo) {
  //subir do no final ate a raiz coletando as pecas movidas
  vector<int> caminho;
  for (int n = fim; arv[n].pai != -1; n = arv[n].pai) {
    caminho.push_back(arv[n].peca);
  }
  //inverter o caminho para comecar da raiz ate o destino
  reverse(caminho.begin(), caminho.end());

  //perguntar se o usuario quer abrir a imagem no visualizador
  int abrirImg = 0;
  lerInteiroSeguro("Abrir 'tabuleiro.ppm' no visualizador durante a animacao? (1 = Sim, 0 = Nao): ", abrirImg);

  //reproduzir passo a passo a partir do tabuleiro inicial
  vector<vector<int>> tab = tabInicial;
  for (size_t i = 0; i <= caminho.size(); i++) {
    if (i > 0) {
      moverPeca(tab, N, caminho[i - 1]);
    }
    //limpar a tela do terminal e voltar ao topo
    cout << "\033[2J\033[H";
    cout << "Passo " << i << " de " << caminho.size();
    if (i > 0) {
      cout << " (peca " << caminho[i - 1] << ")";
    }
    cout << "\n\n";
    imprimirTabuleiro(tab, N);
    cout.flush();

    //salvar a imagem desse passo
    salvarTabuleiro(tab, N, R, G, B, largura, altura, valorMaximo, "tabuleiro.ppm");
    if (i == 0 && abrirImg == 1) {
      abrirVisualizadorPPM("tabuleiro.ppm");
    }
    //pausa entre os passos da animacao
    this_thread::sleep_for(chrono::milliseconds(700));
  }
  cout << "\nFim da reproducao." << endl;
}

//funcao para exportar a partida e a arvore no formato RC216-L7
bool exportarPartida(const string& nome, int N, const string& caminhoImg,
                     const vector<vector<int>>& tabInicial,
                     const vector<No>& arv, int atual) {
  //abrir o arquivo de exportacao
  ofstream f(nome);
  if (!f.is_open()) {
    return false;
  }

  //escrever cabecalho, tamanho, imagem, total de nos e no atual
  f << RC216_FORMATO << " RC216_VERIFICACAO = " << RC216_VERIFICACAO << "\n";
  f << N << "\n";
  f << caminhoImg << "\n";
  f << arv.size() << " " << atual << "\n";

  //escrever o tabuleiro inicial da raiz
  for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) {
      f << tabInicial[i][j] << " ";
    }
    f << "\n";
  }

  //escrever cada no da arvore (indice, pai e peca movida)
  for (size_t i = 0; i < arv.size(); i++) {
    f << i << " " << arv[i].pai << " " << arv[i].peca << "\n";
  }

  return static_cast<bool>(f);
}

//funcao para importar e validar uma partida salva no formato RC216-L7
bool importarPartida(const string& nome, int& N, string& caminhoImg,
                     vector<vector<int>>& tabInicial, vector<No>& arvore,
                     int& atual, vector<vector<int>>& tabAtual, string& erro) {
  //abrir o arquivo para leitura
  ifstream f(nome);
  if (!f.is_open()) {
    erro = "nao foi possivel abrir o arquivo";
    return false;
  }

  //verificar cabecalho e constante de verificacao
  string formato, nomeConstante, igual;
  int verificacao = 0;
  if (!(f >> formato >> nomeConstante >> igual >> verificacao) ||
      formato != RC216_FORMATO ||
      nomeConstante != "RC216_VERIFICACAO" ||
      igual != "=" ||
      verificacao != RC216_VERIFICACAO) {
    erro = "cabecalho invalido (esperado RC216-L7 RC216_VERIFICACAO = 2026)";
    return false;
  }

  //ler e validar o tamanho N do tabuleiro
  int n = 0;
  if (!(f >> n) || n < 2 || n > 6) {
    erro = "N invalido";
    return false;
  }
  f.ignore(numeric_limits<streamsize>::max(), '\n');

  //ler e validar o caminho da imagem
  string img;
  if (!getline(f, img) || img.empty()) {
    erro = "caminho da imagem invalido";
    return false;
  }

  //ler e validar total de nos e indice do no atual
  int total = 0, noAtual = 0;
  if (!(f >> total >> noAtual) || total < 1 || total > 1000000) {
    erro = "total de nos invalido";
    return false;
  }
  if (noAtual < 0 || noAtual >= total) {
    erro = "no atual inexistente";
    return false;
  }

  //ler e validar o tabuleiro da raiz (deve conter 0 até N*N-1 sem repeticao)
  vector<vector<int>> raiz(n, vector<int>(n));
  vector<bool> visto(n * n, false);
  for (int i = 0; i < n; i++) {
    for (int j = 0; j < n; j++) {
      int v;
      if (!(f >> v) || v < 0 || v >= n * n || visto[v]) {
        erro = "tabuleiro da raiz invalido";
        return false;
      }
      visto[v] = true;
      raiz[i][j] = v;
    }
  }

  //ler e validar cada no da arvore e reconstruir os filhos
  vector<No> nos(total);
  vector<vector<vector<int>>> estados(total);
  for (int i = 0; i < total; i++) {
    int idx, pai, peca;
    if (!(f >> idx >> pai >> peca) || idx != i) {
      erro = "no fora de ordem ou incompleto";
      return false;
    }
    nos[i].pai = pai;
    nos[i].peca = peca;

    if (i == 0) {
      //a raiz deve ter pai -1 e peca 0
      if (pai != -1 || peca != 0) {
        erro = "a raiz deve ter pai -1 e peca 0";
        return false;
      }
      estados[0] = raiz;
    } else {
      //verificar se o pai ja existe e se a peca e valida
      if (pai < 0 || pai >= i) {
        erro = "pai invalido";
        return false;
      }
      if (peca < 1 || peca > n * n - 1) {
        erro = "peca invalida";
        return false;
      }
      //evitar ramos filhos duplicados com a mesma peca a partir do mesmo pai
      for (int irmao : nos[pai].filhos) {
        if (nos[irmao].peca == peca) {
          erro = "ramo duplicado";
          return false;
        }
      }
      //aplicar o movimento a partir do estado do pai e validar se e legal
      estados[i] = estados[pai];
      if (!moverPeca(estados[i], n, peca)) {
        erro = "jogada ilegal no no " + to_string(i);
        return false;
      }
      //registrar o filho no pai
      nos[pai].filhos.push_back(i);
    }
  }

  //verificar se existem dados extras inesperados apos o ultimo no
  string extra;
  if (f >> extra) {
    erro = "dados extras no fim do arquivo";
    return false;
  }

  //atribuir os dados validados as variaveis principais do jogo
  N = n;
  caminhoImg = img;
  tabInicial = raiz;
  arvore = nos;
  atual = noAtual;
  tabAtual = estados[noAtual];
  return true;
}

//funcao principal do loop de jogadas
void jogar(vector<vector<int>>& tabuleiro, int N, const vector<vector<int>>& tabInicial,
           vector<No>& arvore, int& atual, const string& caminhoImg,
           const vector<vector<int>>& R, const vector<vector<int>>& G,
           const vector<vector<int>>& B, int largura, int altura, int valorMaximo) {
  cout << "Comandos: numero da peca = mover | 0 = desfazer | -1 = refazer"
       << " | -2 = animar caminho | -3 = sair | -4 = exportar" << endl;

  //enquanto o tabuleiro nao estiver resolvido, processar comandos e jogadas
  while (!tabuleiroResolvido(tabuleiro, N)) {
    int M = 0;
    if (!lerInteiroSeguro("Digite a peca (ou comando): ", M)) {
      break;
    }

    if (M == -3) {
      //sair do loop do jogo
      break;
    } else if (M == 0) {
      //desfazer a ultima jogada
      if (!desfazer(tabuleiro, N, arvore, atual)) {
        cout << "Nada para desfazer." << endl;
        continue;
      }
    } else if (M == -1) {
      //refazer jogada (ou escolher entre ramos alternativos)
      int qtd = static_cast<int>(arvore[atual].filhos.size());
      if (qtd == 0) {
        cout << "Nada para refazer." << endl;
        continue;
      }
      int k = 0;
      if (qtd > 1) {
        cout << "Caminhos disponiveis:" << endl;
        for (int i = 0; i < qtd; i++) {
          cout << "  " << i << " - mover a peca " << arvore[arvore[atual].filhos[i]].peca << endl;
        }
        if (!lerInteiroSeguro("Escolha o caminho: ", k)) {
          continue;
        }
      }
      if (!refazer(tabuleiro, N, arvore, atual, k)) {
        cout << "Caminho invalido." << endl;
        continue;
      }
    } else if (M == -2) {
      //animar o caminho da raiz ate um no escolhido
      cout << "Nos da arvore (indice: pai, peca):" << endl;
      for (size_t i = 0; i < arvore.size(); i++) {
        cout << "  " << i << ": pai " << arvore[i].pai << ", peca " << arvore[i].peca;
        if (static_cast<int>(i) == atual) {
          cout << "  <- atual";
        }
        cout << endl;
      }
      int fim = -1;
      if (!lerInteiroSeguro("Indice do no final: ", fim) ||
          fim < 0 || fim >= static_cast<int>(arvore.size())) {
        cout << "No invalido." << endl;
        continue;
      }
      animarCaminho(tabInicial, N, arvore, fim, R, G, B, largura, altura, valorMaximo);
      salvarTabuleiro(tabuleiro, N, R, G, B, largura, altura, valorMaximo, "tabuleiro.ppm");
      continue;
    } else if (M == -4) {
      //exportar a partida atual para arquivo
      string nome;
      cout << "Nome do arquivo para exportar: ";
      getline(cin, nome);
      if (nome.empty()) {
        cout << "Nome de arquivo invalido." << endl;
        continue;
      }
      if (exportarPartida(nome, N, caminhoImg, tabInicial, arvore, atual)) {
        cout << "Partida exportada." << endl;
      } else {
        cout << "Erro ao exportar." << endl;
      }
      continue;
    } else {
      //verificar se o numero da peca esta dentro do intervalo valido
      if (M < 1 || M > N * N - 1) {
        cout << "Escolha uma peca entre 1 e " << N * N - 1 << "." << endl;
        continue;
      }
      //tentar mover a peca e registrar na arvore se for valido
      if (moverPeca(tabuleiro, N, M)) {
        registrarJogada(arvore, atual, M);
      } else {
        cout << "Movimento invalido." << endl;
        continue;
      }
    }

    //imprimir o tabuleiro atualizado e salvar a imagem PPM
    imprimirTabuleiro(tabuleiro, N);
    salvarTabuleiro(tabuleiro, N, R, G, B, largura, altura, valorMaximo, "tabuleiro.ppm");
  }
}

int main() {
  //variavel para armazenar o tamanho do tabuleiro
  int N = 0;

  //solicitar ao usuario o tamanho do tabuleiro, que deve ser entre 2 e 6
  do {
    if (!lerInteiroSeguro("Digite o tamanho do tabuleiro (N entre 2 e 6): ", N)) {
      return 0;
    }
    //verificar se o valor digitado é valido
    if (N < 2 || N > 6) {
      cout << "Numero invalido, digite um valor entre 2 e 6." << endl;
    }
  } while (N < 2 || N > 6);

  //solicitar o caminho da imagem PPM ou usar o padrao ao pressionar Enter
  string caminhoImg;
  cout << "Caminho da imagem PPM (Enter para 'files/tucano_740x740.ppm'): ";
  getline(cin, caminhoImg);
  if (caminhoImg.empty()) {
    caminhoImg = "files/tucano_740x740.ppm";
  }

  //variaveis para armazenar dimensoes, valor maximo e pixels da imagem
  int larguraImagem = 0, alturaImagem = 0, valorMaximo = 255;
  vector<vector<int>> imgVermelho, imgVerde, imgAzul;

  //tentar carregar a imagem; se falhar, pedir outro caminho
  while (!lerPPM(caminhoImg, larguraImagem, alturaImagem, valorMaximo,
                 imgVermelho, imgVerde, imgAzul)) {
    cout << "Nao foi possivel ler a imagem '" << caminhoImg << "'." << endl;
    cout << "Certifique-se de que o arquivo PPM (P3 ou P6) existe no caminho indicado." << endl;
    cout << "Informe outro caminho de imagem PPM: ";
    if (!getline(cin, caminhoImg)) {
      return 0;
    }
  }
  cout << "Imagem carregada: " << larguraImagem << "x" << alturaImagem << " (max " << valorMaximo << ")" << endl;

  //verificar se a imagem tem pixels suficientes para dividir em N partes
  if (larguraImagem < N || alturaImagem < N) {
    cout << "Imagem pequena demais para esse tamanho de tabuleiro." << endl;
    return 1;
  }

  //criar e preencher o tabuleiro resolvido inicial
  vector<vector<int>> tabuleiro(N, vector<int>(N));
  for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) {
      if (i == N - 1 && j == N - 1) {
        //ultima posicao comeca com 0 (espaco vazio)
        tabuleiro[i][j] = 0;
      } else {
        //preencher com valores de 1 a N*N-1
        tabuleiro[i][j] = (i * N) + j + 1;
      }
    }
  }

  //iniciar o gerador de numeros aleatorios
  srand(static_cast<unsigned int>(time(nullptr)));
  vector<int> movimentos;
  int linhaVazia = N - 1, colunaVazia = N - 1;

  //embaralhar o tabuleiro por movimentos validos ate nao estar resolvido
  do {
    movimentos.clear();
    for (int i = 0; i < N * N * N; i++) {
      //listar as posicoes vizinhas validas ao redor do espaco vazio
      vector<pair<int, int>> vizinhas;
      if (linhaVazia > 0) {
        vizinhas.push_back({linhaVazia - 1, colunaVazia});
      }
      if (linhaVazia < N - 1) {
        vizinhas.push_back({linhaVazia + 1, colunaVazia});
      }
      if (colunaVazia > 0) {
        vizinhas.push_back({linhaVazia, colunaVazia - 1});
      }
      if (colunaVazia < N - 1) {
        vizinhas.push_back({linhaVazia, colunaVazia + 1});
      }

      //escolher uma vizinha aleatoria e trocar com o espaco vazio
      pair<int, int> escolhida = vizinhas[rand() % vizinhas.size()];
      movimentos.push_back(tabuleiro[escolhida.first][escolhida.second]);
      swap(tabuleiro[escolhida.first][escolhida.second], tabuleiro[linhaVazia][colunaVazia]);
      linhaVazia = escolhida.first;
      colunaVazia = escolhida.second;
    }
  } while (tabuleiroResolvido(tabuleiro, N));

  //salvar a imagem inicial embaralhada e imprimir o tabuleiro
  salvarTabuleiro(tabuleiro, N, imgVermelho, imgVerde, imgAzul,
                  larguraImagem, alturaImagem, valorMaximo, "tabuleiro.ppm");
  imprimirTabuleiro(tabuleiro, N);

  //guardar copia do tabuleiro inicial (raiz da arvore)
  vector<vector<int>> tabInicial = tabuleiro;

  //menu principal do programa
  int opcao = 0;
  cout << "Escolha uma opcao:" << endl;
  cout << "1 - Jogar" << endl;
  cout << "2 - Solucao passo a passo" << endl;
  cout << "3 - Importar partida" << endl;
  if (!lerInteiroSeguro("Opcao: ", opcao)) {
    return 0;
  }

  switch (opcao) {
    case 1: {
      //iniciar partida nova com no raiz (indice 0, pai -1, peca 0)
      vector<No> arvore;
      arvore.push_back({0, -1, {}});
      int atual = 0;
      jogar(tabuleiro, N, tabInicial, arvore, atual, caminhoImg,
            imgVermelho, imgVerde, imgAzul, larguraImagem, alturaImagem, valorMaximo);
      break;
    }
    case 2:
      //desfazer os movimentos do embaralhamento de tras para frente ate resolver
      for (int i = static_cast<int>(movimentos.size()) - 1; i >= 0; --i) {
        moverPeca(tabuleiro, N, movimentos[i]);
        salvarTabuleiro(tabuleiro, N, imgVermelho, imgVerde, imgAzul,
                        larguraImagem, alturaImagem, valorMaximo,
                        "passo_" + to_string(movimentos.size() - i) + ".ppm");
        imprimirTabuleiro(tabuleiro, N);
        cout << "\n";
      }
      cout << "Tabuleiro resolvido: " << endl;
      break;
    case 3: {
      //importar uma partida salva anteriormente
      string nome, erro, imgImportada;
      cout << "Nome do arquivo para importar: ";
      getline(cin, nome);

      int n2 = N, atual = 0;
      vector<vector<int>> raiz, tabAtual;
      vector<No> arvore;

      //validar e importar os dados do arquivo
      if (!importarPartida(nome, n2, imgImportada, raiz, arvore, atual, tabAtual, erro)) {
        cout << "Erro ao importar: " << erro << endl;
        break;
      }

      //recarregar a imagem associada a partida importada
      if (!lerPPM(imgImportada, larguraImagem, alturaImagem, valorMaximo,
                  imgVermelho, imgVerde, imgAzul)) {
        cout << "Nao foi possivel ler a imagem '" << imgImportada << "' da partida importada." << endl;
        break;
      }

      //atualizar estado atual e retomar o jogo
      N = n2;
      tabuleiro = tabAtual;
      cout << "Partida importada. Tabuleiro atual:" << endl;
      imprimirTabuleiro(tabuleiro, N);
      jogar(tabuleiro, N, raiz, arvore, atual, imgImportada,
            imgVermelho, imgVerde, imgAzul, larguraImagem, alturaImagem, valorMaximo);
      break;
    }
    default:
      cout << "Opcao invalida." << endl;
      break;
  }

  //verificar se o tabuleiro esta resolvido ao final
  if (tabuleiroResolvido(tabuleiro, N)) {
    //imprimir mensagem de vitoria
    cout << "Parabens, voce venceu o jogo!" << endl;
  }

  return 0;
}