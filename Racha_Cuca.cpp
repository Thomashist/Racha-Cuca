#include <iostream>
#include <vector>
#include <utility>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <string>
#include <algorithm>
#include <limits>
#include <thread>   // sleep_for (pausa da animacao)
#include <chrono>   // milliseconds

using namespace std;

// Identificadores do formato de exportacao (conforme o enunciado)
const string RC216_FORMATO = "RC216-L7";
const int RC216_VERIFICACAO = 2026;

// No da arvore de historico: guarda apenas a peca movida, o pai e os filhos
struct No {
  int peca;            // peca movida para chegar neste no (0 na raiz)
  int pai;             // indice do pai (-1 na raiz)
  vector<int> filhos;  // indices dos filhos
};

// Le um inteiro com seguranca, limpando o buffer caso o usuario digite letras/simbolos
bool lerInteiroSeguro(const string& prompt, int& destino) {
  while (true) {
    cout << prompt;
    if (cin >> destino) {
      cin.ignore(numeric_limits<streamsize>::max(), '\n');
      return true;
    }
    if (cin.eof()) return false;
    cout << "Entrada invalida. Digite um numero inteiro." << endl;
    cin.clear();
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
  }
}

bool tabuleiroResolvido(const vector<vector<int>>& tabuleiro, int N) {
  int valorEsperado = 1;
  for (int i = 0; i < N; ++i) {
    for (int j = 0; j < N; ++j) {
      if (i == N - 1 && j == N - 1) {
        if (tabuleiro[i][j] != 0) return false;
      } else {
        if (tabuleiro[i][j] != valorEsperado) return false;
        ++valorEsperado;
      }
    }
  }
  return true;
}

bool lerPPM(const string& caminho, int& largura, int& altura, int& maxVal,
            vector<vector<int>>& R, vector<vector<int>>& G, vector<vector<int>>& B) {
  ifstream f(caminho, ios::binary);
  if (!f.is_open()) return false;

  string formato;
  f >> formato;
  if (formato != "P3" && formato != "P6") return false;

  auto lerInt = [&](int& v) -> bool {
    while (true) {
      f >> ws;
      if (f.peek() == '#') {
        string lixo;
        getline(f, lixo);
      } else {
        break;
      }
    }
    return static_cast<bool>(f >> v);
  };

  if (!lerInt(largura) || !lerInt(altura) || !lerInt(maxVal)) return false;
  if (largura <= 0 || altura <= 0 || maxVal <= 0 || maxVal > 65535) return false;

  R.assign(altura, vector<int>(largura));
  G = R;
  B = R;

  if (formato == "P3") {
    for (int y = 0; y < altura; y++) {
      for (int x = 0; x < largura; x++) {
        if (!(f >> R[y][x] >> G[y][x] >> B[y][x])) return false;
        if (R[y][x] < 0 || R[y][x] > maxVal ||
            G[y][x] < 0 || G[y][x] > maxVal ||
            B[y][x] < 0 || B[y][x] > maxVal) return false;
      }
    }
  } else {
    // Consome exatamente o fim de linha do cabecalho (suporta LF '\n' e CRLF '\r\n')
    int ch = f.get();
    if (ch == '\r' && f.peek() == '\n') {
      f.get();
    }

    int bytes = (maxVal < 256) ? 1 : 2;
    auto lerByte = [&](int& v) {
      unsigned char a = static_cast<unsigned char>(f.get());
      if (bytes == 1) {
        v = a;
      } else {
        unsigned char b = static_cast<unsigned char>(f.get());
        v = (a << 8) | b;
      }
    };
    for (int y = 0; y < altura; y++) {
      for (int x = 0; x < largura; x++) {
        lerByte(R[y][x]);
        lerByte(G[y][x]);
        lerByte(B[y][x]);
      }
    }
    if (!f) return false;
  }
  return true;
}

// Inicio da faixa k quando `total` pixels sao divididos em N faixas.
// Cobre 100% da imagem mesmo quando total nao e divisivel por N.
int inicioFaixa(int k, int total, int N) {
  return k * total / N;
}

// Salva o tabuleiro em PPM (P3) e retorna true se a gravacao teve sucesso.
bool salvarTabuleiro(const vector<vector<int>>& tabuleiro, int N,
                     const vector<vector<int>>& imgVermelho,
                     const vector<vector<int>>& imgVerde,
                     const vector<vector<int>>& imgAzul,
                     int largura, int altura, int valorMaximo, const string& nomeArquivo) {
  vector<int> linhaDe(altura), colunaDe(largura);
  for (int i = 0; i < N; i++) {
    for (int y = inicioFaixa(i, altura, N); y < inicioFaixa(i + 1, altura, N); y++) linhaDe[y] = i;
    for (int x = inicioFaixa(i, largura, N); x < inicioFaixa(i + 1, largura, N); x++) colunaDe[x] = i;
  }

  ofstream saida(nomeArquivo);
  if (!saida.is_open()) {
    cout << "Aviso: nao foi possivel abrir '" << nomeArquivo << "' para gravacao." << endl;
    return false;
  }

  saida << "P3\n";
  saida << largura << " " << altura << "\n";
  saida << valorMaximo << "\n";

  for (int y = 0; y < altura; y++) {
    for (int x = 0; x < largura; x++) {
      int i = linhaDe[y], j = colunaDe[x];
      int valor = tabuleiro[i][j];
      int vermelho, verde, azul;

      if (valor == 0) {
        vermelho = verde = azul = 0;
      } else {
        int ro = (valor - 1) / N, co = (valor - 1) % N;
        int ch = inicioFaixa(i + 1, altura, N) - inicioFaixa(i, altura, N);
        int cw = inicioFaixa(j + 1, largura, N) - inicioFaixa(j, largura, N);
        int sh = inicioFaixa(ro + 1, altura, N) - inicioFaixa(ro, altura, N);
        int sw = inicioFaixa(co + 1, largura, N) - inicioFaixa(co, largura, N);
        int dy = y - inicioFaixa(i, altura, N);
        int dx = x - inicioFaixa(j, largura, N);
        int yOriginal = inicioFaixa(ro, altura, N) + dy * sh / ch;
        int xOriginal = inicioFaixa(co, largura, N) + dx * sw / cw;
        vermelho = imgVermelho[yOriginal][xOriginal];
        verde = imgVerde[yOriginal][xOriginal];
        azul = imgAzul[yOriginal][xOriginal];
      }
      saida << vermelho << " " << verde << " " << azul << " ";
    }
    saida << "\n";
  }

  bool ok = static_cast<bool>(saida);
  saida.close();
  if (!ok) {
    cout << "Aviso: erro ao gravar '" << nomeArquivo << "'." << endl;
  }
  return ok;
}

void imprimirTabuleiro(const vector<vector<int>>& tabuleiro, int N) {
  for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) {
      if (tabuleiro[i][j] == 0) {
        cout << "   ";
      } else {
        if (tabuleiro[i][j] < 10) cout << " ";
        cout << tabuleiro[i][j] << " ";
      }
    }
    cout << "\n";
  }
}

bool moverPeca(vector<vector<int>>& tab, int N, int valor) {
  int lp = -1, cp = -1, lv = -1, cv = -1;
  for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) {
      if (tab[i][j] == valor) { lp = i; cp = j; }
      if (tab[i][j] == 0) { lv = i; cv = j; }
    }
  }
  if (lp == -1 || lv == -1) return false;
  if (abs(lp - lv) + abs(cp - cv) != 1) return false;
  swap(tab[lp][cp], tab[lv][cv]);
  return true;
}

void registrarJogada(vector<No>& arv, int& atual, int peca) {
  for (int f : arv[atual].filhos) {
    if (arv[f].peca == peca) { atual = f; return; }
  }
  arv.push_back({peca, atual, {}});
  int novo = static_cast<int>(arv.size()) - 1;
  arv[atual].filhos.push_back(novo);
  atual = novo;
}

bool desfazer(vector<vector<int>>& tab, int N, vector<No>& arv, int& atual) {
  if (arv[atual].pai == -1) return false;
  moverPeca(tab, N, arv[atual].peca);
  atual = arv[atual].pai;
  return true;
}

bool refazer(vector<vector<int>>& tab, int N, vector<No>& arv, int& atual, int k) {
  if (k < 0 || k >= static_cast<int>(arv[atual].filhos.size())) return false;
  int filho = arv[atual].filhos[k];
  moverPeca(tab, N, arv[filho].peca);
  atual = filho;
  return true;
}

// Abre a imagem no visualizador padrao do sistema operacional (sem travar o terminal)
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

// ANIMACAO: reproduz no terminal e atualiza tabuleiro.ppm a cada quadro
void animarCaminho(const vector<vector<int>>& tabInicial, int N,
                   const vector<No>& arv, int fim,
                   const vector<vector<int>>& R, const vector<vector<int>>& G,
                   const vector<vector<int>>& B, int largura, int altura, int valorMaximo) {
  vector<int> caminho;
  for (int n = fim; arv[n].pai != -1; n = arv[n].pai) {
    caminho.push_back(arv[n].peca);
  }
  reverse(caminho.begin(), caminho.end());

  int abrirImg = 0;
  lerInteiroSeguro("Abrir 'tabuleiro.ppm' no visualizador durante a animacao? (1 = Sim, 0 = Nao): ", abrirImg);

  vector<vector<int>> tab = tabInicial;
  for (size_t i = 0; i <= caminho.size(); i++) {
    if (i > 0) moverPeca(tab, N, caminho[i - 1]);
    cout << "\033[2J\033[H"; // codigo ANSI: limpa a tela e volta ao topo
    cout << "Passo " << i << " de " << caminho.size();
    if (i > 0) cout << " (peca " << caminho[i - 1] << ")";
    cout << "\n\n";
    imprimirTabuleiro(tab, N);
    cout.flush();

    salvarTabuleiro(tab, N, R, G, B, largura, altura, valorMaximo, "tabuleiro.ppm");
    if (i == 0 && abrirImg == 1) {
      abrirVisualizadorPPM("tabuleiro.ppm");
    }
    this_thread::sleep_for(chrono::milliseconds(700));
  }
  cout << "\nFim da reproducao." << endl;
}

// EXPORTACAO: grava a partida em texto com cabecalho explicito RC216-L7 RC216_VERIFICACAO = 2026
bool exportarPartida(const string& nome, int N, const string& caminhoImg,
                     const vector<vector<int>>& tabInicial,
                     const vector<No>& arv, int atual) {
  ofstream f(nome);
  if (!f.is_open()) return false;

  f << RC216_FORMATO << " RC216_VERIFICACAO = " << RC216_VERIFICACAO << "\n";
  f << N << "\n";
  f << caminhoImg << "\n";
  f << arv.size() << " " << atual << "\n";
  for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) f << tabInicial[i][j] << " ";
    f << "\n";
  }
  for (size_t i = 0; i < arv.size(); i++) {
    f << i << " " << arv[i].pai << " " << arv[i].peca << "\n";
  }
  return static_cast<bool>(f);
}

// IMPORTACAO: le para variaveis temporarias, valida tudo e so no final aplica
bool importarPartida(const string& nome, int& N, string& caminhoImg,
                     vector<vector<int>>& tabInicial, vector<No>& arvore,
                     int& atual, vector<vector<int>>& tabAtual, string& erro) {
  ifstream f(nome);
  if (!f.is_open()) { erro = "nao foi possivel abrir o arquivo"; return false; }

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

  int n = 0;
  if (!(f >> n) || n < 2 || n > 6) { erro = "N invalido"; return false; }
  f.ignore(numeric_limits<streamsize>::max(), '\n');

  string img;
  if (!getline(f, img) || img.empty()) { erro = "caminho da imagem invalido"; return false; }

  int total = 0, noAtual = 0;
  if (!(f >> total >> noAtual) || total < 1 || total > 1000000) { erro = "total de nos invalido"; return false; }
  if (noAtual < 0 || noAtual >= total) { erro = "no atual inexistente"; return false; }

  vector<vector<int>> raiz(n, vector<int>(n));
  vector<bool> visto(n * n, false);
  for (int i = 0; i < n; i++) {
    for (int j = 0; j < n; j++) {
      int v;
      if (!(f >> v) || v < 0 || v >= n * n || visto[v]) { erro = "tabuleiro da raiz invalido"; return false; }
      visto[v] = true;
      raiz[i][j] = v;
    }
  }

  vector<No> nos(total);
  vector<vector<vector<int>>> estados(total);
  for (int i = 0; i < total; i++) {
    int idx, pai, peca;
    if (!(f >> idx >> pai >> peca) || idx != i) { erro = "no fora de ordem ou incompleto"; return false; }
    nos[i].pai = pai;
    nos[i].peca = peca;

    if (i == 0) {
      if (pai != -1 || peca != 0) { erro = "a raiz deve ter pai -1 e peca 0"; return false; }
      estados[0] = raiz;
    } else {
      if (pai < 0 || pai >= i) { erro = "pai invalido"; return false; }
      if (peca < 1 || peca > n * n - 1) { erro = "peca invalida"; return false; }
      for (int irmao : nos[pai].filhos) {
        if (nos[irmao].peca == peca) { erro = "ramo duplicado"; return false; }
      }
      estados[i] = estados[pai];
      if (!moverPeca(estados[i], n, peca)) { erro = "jogada ilegal no no " + to_string(i); return false; }
      nos[pai].filhos.push_back(i);
    }
  }

  string extra;
  if (f >> extra) { erro = "dados extras no fim do arquivo"; return false; }

  N = n;
  caminhoImg = img;
  tabInicial = raiz;
  arvore = nos;
  atual = noAtual;
  tabAtual = estados[noAtual];
  return true;
}

// Loop do jogo (usado tanto para partida nova quanto para partida importada)
void jogar(vector<vector<int>>& tabuleiro, int N, const vector<vector<int>>& tabInicial,
           vector<No>& arvore, int& atual, const string& caminhoImg,
           const vector<vector<int>>& R, const vector<vector<int>>& G,
           const vector<vector<int>>& B, int largura, int altura, int valorMaximo) {
  cout << "Comandos: numero da peca = mover | 0 = desfazer | -1 = refazer"
       << " | -2 = animar caminho | -3 = sair | -4 = exportar" << endl;

  while (!tabuleiroResolvido(tabuleiro, N)) {
    int M = 0;
    if (!lerInteiroSeguro("Digite a peca (ou comando): ", M)) break;

    if (M == -3) {
      break;
    } else if (M == 0) {
      if (!desfazer(tabuleiro, N, arvore, atual)) {
        cout << "Nada para desfazer." << endl;
        continue;
      }
    } else if (M == -1) {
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
        if (!lerInteiroSeguro("Escolha o caminho: ", k)) continue;
      }
      if (!refazer(tabuleiro, N, arvore, atual, k)) {
        cout << "Caminho invalido." << endl;
        continue;
      }
    } else if (M == -2) {
      cout << "Nos da arvore (indice: pai, peca):" << endl;
      for (size_t i = 0; i < arvore.size(); i++) {
        cout << "  " << i << ": pai " << arvore[i].pai << ", peca " << arvore[i].peca;
        if (static_cast<int>(i) == atual) cout << "  <- atual";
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
      string nome;
      cout << "Nome do arquivo para exportar: ";
      getline(cin, nome);
      if (nome.empty()) {
        cout << "Nome de arquivo invalido." << endl;
        continue;
      }
      if (exportarPartida(nome, N, caminhoImg, tabInicial, arvore, atual))
        cout << "Partida exportada." << endl;
      else
        cout << "Erro ao exportar." << endl;
      continue;
    } else {
      if (M < 1 || M > N * N - 1) {
        cout << "Escolha uma peca entre 1 e " << N * N - 1 << "." << endl;
        continue;
      }
      if (moverPeca(tabuleiro, N, M)) {
        registrarJogada(arvore, atual, M);
      } else {
        cout << "Movimento invalido." << endl;
        continue;
      }
    }

    imprimirTabuleiro(tabuleiro, N);
    salvarTabuleiro(tabuleiro, N, R, G, B, largura, altura, valorMaximo, "tabuleiro.ppm");
  }
}

int main() {
  int N = 0;
  do {
    if (!lerInteiroSeguro("Digite o tamanho do tabuleiro (N entre 2 e 6): ", N)) return 0;
    if (N < 2 || N > 6) {
      cout << "Numero invalido, digite um valor entre 2 e 6." << endl;
    }
  } while (N < 2 || N > 6);

  string caminhoImg;
  cout << "Caminho da imagem PPM (Enter para 'files/tucano_740x740.ppm'): ";
  getline(cin, caminhoImg);
  if (caminhoImg.empty()) {
    caminhoImg = "files/tucano_740x740.ppm";
  }

  int larguraImagem, alturaImagem, valorMaximo;
  vector<vector<int>> imgVermelho, imgVerde, imgAzul;
  while (!lerPPM(caminhoImg, larguraImagem, alturaImagem, valorMaximo,
                 imgVermelho, imgVerde, imgAzul)) {
    cout << "Nao foi possivel ler a imagem '" << caminhoImg << "'." << endl;
    cout << "Certifique-se de que o arquivo PPM (P3 ou P6) existe no caminho indicado." << endl;
    cout << "Informe outro caminho de imagem PPM: ";
    if (!getline(cin, caminhoImg)) return 0;
  }
  cout << "Imagem carregada: " << larguraImagem << "x" << alturaImagem << " (max " << valorMaximo << ")" << endl;

  if (larguraImagem < N || alturaImagem < N) {
    cout << "Imagem pequena demais para esse tamanho de tabuleiro." << endl;
    return 1;
  }

  vector<vector<int>> tabuleiro(N, vector<int>(N));
  for (int i = 0; i < N; i++) {
    for (int j = 0; j < N; j++) {
      if (i == N - 1 && j == N - 1) tabuleiro[i][j] = 0;
      else tabuleiro[i][j] = (i * N) + j + 1;
    }
  }

  // Embaralha por movimentos validos
  srand(static_cast<unsigned int>(time(nullptr)));
  vector<int> movimentos;
  int linhaVazia = N - 1, colunaVazia = N - 1;
  do {
    movimentos.clear();
    for (int i = 0; i < N * N * N; i++) {
      vector<pair<int, int>> vizinhas;
      if (linhaVazia > 0) vizinhas.push_back({linhaVazia - 1, colunaVazia});
      if (linhaVazia < N - 1) vizinhas.push_back({linhaVazia + 1, colunaVazia});
      if (colunaVazia > 0) vizinhas.push_back({linhaVazia, colunaVazia - 1});
      if (colunaVazia < N - 1) vizinhas.push_back({linhaVazia, colunaVazia + 1});

      pair<int, int> escolhida = vizinhas[rand() % vizinhas.size()];
      movimentos.push_back(tabuleiro[escolhida.first][escolhida.second]);
      swap(tabuleiro[escolhida.first][escolhida.second], tabuleiro[linhaVazia][colunaVazia]);
      linhaVazia = escolhida.first;
      colunaVazia = escolhida.second;
    }
  } while (tabuleiroResolvido(tabuleiro, N));

  salvarTabuleiro(tabuleiro, N, imgVermelho, imgVerde, imgAzul,
                  larguraImagem, alturaImagem, valorMaximo, "tabuleiro.ppm");
  imprimirTabuleiro(tabuleiro, N);

  vector<vector<int>> tabInicial = tabuleiro;

  int opcao = 0;
  cout << "Escolha uma opcao:" << endl;
  cout << "1 - Jogar" << endl;
  cout << "2 - Solucao passo a passo" << endl;
  cout << "3 - Importar partida" << endl;
  if (!lerInteiroSeguro("Opcao: ", opcao)) return 0;

  switch (opcao) {
    case 1: {
      vector<No> arvore;
      arvore.push_back({0, -1, {}});
      int atual = 0;
      jogar(tabuleiro, N, tabInicial, arvore, atual, caminhoImg,
            imgVermelho, imgVerde, imgAzul, larguraImagem, alturaImagem, valorMaximo);
      break;
    }
    case 2:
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
      string nome, erro, imgImportada;
      cout << "Nome do arquivo para importar: ";
      getline(cin, nome);

      int n2 = N, atual = 0;
      vector<vector<int>> raiz, tabAtual;
      vector<No> arvore;
      if (!importarPartida(nome, n2, imgImportada, raiz, arvore, atual, tabAtual, erro)) {
        cout << "Erro ao importar: " << erro << endl;
        break;
      }
      if (!lerPPM(imgImportada, larguraImagem, alturaImagem, valorMaximo,
                  imgVermelho, imgVerde, imgAzul)) {
        cout << "Nao foi possivel ler a imagem '" << imgImportada << "' da partida importada." << endl;
        break;
      }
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

  if (tabuleiroResolvido(tabuleiro, N)) {
    cout << "Parabens, voce venceu o jogo!" << endl;
  }

  return 0;
}