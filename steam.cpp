/*
    ===========================================
             TrabalhoSteam - C++ + MySQL
    ===========================================
    Compile: g++ steam.cpp -o steam -lmysqlclient
    (Linux)  ou  g++ steam.cpp -o steam -I"C:/Program Files/MySQL/MySQL Connector C 6.1/include" -L"C:/Program Files/MySQL/MySQL Connector C 6.1/lib" -lmysqlclient
*/
#define NOMINMAX
#include <iostream>
#include <string>
#include <vector>
#include <iomanip>
#include <limits>
#include <mysql.h>

using namespace std;

// ---------------------------------------------
//  Configuracoes de conexao
// ---------------------------------------------
const char* DB_HOST = "localhost";
const char* DB_USER = "root";
const char* DB_PASS = "2004";
const char* DB_NAME = "TrabalhoSteam";
const int   DB_PORT = 3306;

// ---------------------------------------------
//  Cores ANSI
// ---------------------------------------------
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define BLUE    "\033[34m"
#define CYAN    "\033[36m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define RED     "\033[31m"
#define MAGENTA "\033[35m"
#define BG_DARK "\033[48;5;234m"

// ---------------------------------------------
//  Utilitarios de UI
// ---------------------------------------------
void limparTela() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void pausar() {
    cout << "\n" << YELLOW << "  Pressione ENTER para continuar..." << RESET;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    cin.get();
}

void linha(char c = '-', int tam = 50) {
    cout << CYAN;
    for (int i = 0; i < tam; i++) cout << c;
    cout << RESET << "\n";
}

void cabecalho(const string& titulo) {
    limparTela();
    linha('=');
    cout << BOLD << BLUE
        << "  >  " << titulo << RESET << "\n";
    linha('=');
    cout << "\n";
}

void mensagemSucesso(const string& msg) {
    cout << "\n" << GREEN << "  OK  " << msg << RESET << "\n";
}

void mensagemErro(const string& msg) {
    cout << "\n" << RED << "  ERRO  " << msg << RESET << "\n";
}

int lerInt(const string& prompt) {
    int val;
    while (true) {
        cout << YELLOW << "  " << prompt << RESET;
        if (cin >> val) { cin.ignore(); return val; }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        mensagemErro("Valor invalido. Tente novamente.");
    }
}

float lerFloat(const string& prompt) {
    float val;
    while (true) {
        cout << YELLOW << "  " << prompt << RESET;
        if (cin >> val) { cin.ignore(); return val; }
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        mensagemErro("Valor invalido. Tente novamente.");
    }
}

string lerString(const string& prompt) {
    string val;
    cout << YELLOW << "  " << prompt << RESET;
    getline(cin, val);
    return val;
}

// ---------------------------------------------
//  Classe principal do sistema
// ---------------------------------------------
class SteamDB {
private:
    MYSQL* conn;
    int    usuarioLogado = 0;
    string nomeLogado = "";

public:
    // -- Conexao ------------------------------
    bool conectar() {
        conn = mysql_init(NULL);
        if (!conn) { cerr << RED << "Falha ao iniciar MySQL.\n" << RESET; return false; }
        if (!mysql_real_connect(conn, DB_HOST, DB_USER, DB_PASS, DB_NAME, DB_PORT, NULL, 0)) {
            cerr << RED << "Erro de conexao: " << mysql_error(conn) << RESET << "\n";
            return false;
        }
        // Permite acentos
        mysql_set_character_set(conn, "utf8mb4");
        return true;
    }

    void desconectar() { if (conn) mysql_close(conn); }

    // -- Executa query simples -----------------
    bool executar(const string& sql) {
        if (mysql_query(conn, sql.c_str())) {
            mensagemErro(mysql_error(conn));
            return false;
        }
        return true;
    }

    // -- Chama uma PROCEDURE e exibe o erro se houver --
    bool chamarProcedure(const string& call) {
        if (mysql_query(conn, call.c_str())) {
            mensagemErro(mysql_error(conn));
            return false;
        }
        // descarta resultsets extras (necessario apos CALL)
        MYSQL_RES* res;
        do { res = mysql_store_result(conn); if (res) mysql_free_result(res); } while (!mysql_next_result(conn));
        return true;
    }

    // -- Escape de string contra SQL Injection -
    string esc(const string& s) {
        string buf(s.size() * 2 + 1, '\0');
        unsigned long len = mysql_real_escape_string(conn, &buf[0], s.c_str(), s.size());
        buf.resize(len);
        return buf;
    }

    // ==========================================
    //  TELA DE LOGIN / CADASTRO
    // ==========================================
    void telaInicial() {
        while (true) {
            cabecalho("STEAM  -  Bem-vindo");
            cout << BOLD;
            cout << "  [1]  Login\n";
            cout << "  [2]  Criar conta\n";
            cout << "  [0]  Sair\n" << RESET;
            linha();
            int op = lerInt("Opcao: ");
            if (op == 1) { if (login()) menuPrincipal(); }
            else if (op == 2) criarConta();
            else if (op == 0) break;
        }
    }

    bool login() {
        cabecalho("LOGIN");
        string email = lerString("Email: ");
        string senha = lerString("Senha: ");

        string sql = "SELECT id, nome FROM usuario WHERE email='" + esc(email) +
            "' AND senha='" + esc(senha) + "' LIMIT 1";

        if (mysql_query(conn, sql.c_str())) { mensagemErro(mysql_error(conn)); pausar(); return false; }

        MYSQL_RES* res = mysql_store_result(conn);
        MYSQL_ROW  row = mysql_fetch_row(res);
        if (row) {
            usuarioLogado = stoi(row[0]);
            nomeLogado = row[1];
            mysql_free_result(res);
            mensagemSucesso("Login realizado! Ola, " + nomeLogado + "!");
            pausar();
            return true;
        }
        mysql_free_result(res);
        mensagemErro("Email ou senha incorretos.");
        pausar();
        return false;
    }

    void criarConta() {
        cabecalho("CRIAR CONTA");
        string nome = lerString("Nome: ");
        string email = lerString("Email: ");
        string senha = lerString("Senha: ");
        float saldo = lerFloat("Saldo inicial (R$): ");

        string call = "CALL CriarUsuario('" + esc(nome) + "','" + esc(email) +
            "','" + esc(senha) + "'," + to_string(saldo) + ")";

        if (chamarProcedure(call)) mensagemSucesso("Conta criada com sucesso!");
        pausar();
    }

    // ==========================================
    //  MENU PRINCIPAL (pos-login)
    // ==========================================
    void menuPrincipal() {
        while (true) {
            cabecalho("STEAM  -  " + nomeLogado);
            cout << BOLD;
            cout << "  [1]  Loja\n";
            cout << "  [2]  Minha Biblioteca\n";
            cout << "  [3]  Publicar Jogo\n";
            cout << "  [4]  Excluir Jogo (publicador)\n";
            cout << "  [5]  Comentar em um Jogo\n";
            cout << "  [6]  Ver todos os Usuarios\n";
            cout << "  [7]  Log de Jogos Excluidos\n";
            cout << "  [0]  Logout\n" << RESET;
            linha();
            int op = lerInt("Opcao: ");
            switch (op) {
            case 1: telaLoja();        break;
            case 2: telajBiblioteca(); break;
            case 3: publicarJogo();    break;
            case 4: excluirJogo();     break;
            case 5: comentarJogo();    break;
            case 6: verUsuarios();     break;
            case 7: logExclusao();     break;
            case 0:
                usuarioLogado = 0;
                nomeLogado = "";
                return;
            }
        }
    }

    // ==========================================
    //  LOJA
    // ==========================================
    void telaLoja() {
        cabecalho("LOJA");

        if (mysql_query(conn, "SELECT * FROM VerLoja")) {
            mensagemErro(mysql_error(conn)); pausar(); return;
        }

        MYSQL_RES* res = mysql_store_result(conn);

        // Cabecalho da tabela
        cout << BOLD << CYAN
            << left
            << setw(22) << "  Jogo"
            << setw(10) << "Preco"
            << setw(14) << "Categoria"
            << setw(18) << "Criador"
            << "Descricao\n" << RESET;
        linha();

        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            cout << left
                << "  " << setw(20) << (row[0] ? row[0] : "-")
                << "R$" << setw(8) << (row[1] ? row[1] : "-")
                << setw(14) << (row[2] ? row[2] : "-")
                << setw(18) << (row[3] ? row[3] : "-")
                << (row[4] ? row[4] : "-") << "\n";
        }
        mysql_free_result(res);

        linha();
        cout << "\n  [1] Comprar jogo   [0] Voltar\n";
        int op = lerInt("Opcao: ");
        if (op == 1) comprarJogo();
    }

    void comprarJogo() {
        cabecalho("COMPRAR JOGO");
        listarJogosNumerados();

        int idJogo = lerInt("ID do jogo: ");

        string call = "CALL CompraJogo(" + to_string(usuarioLogado) +
            "," + to_string(idJogo) + ")";

        if (chamarProcedure(call)) mensagemSucesso("Jogo adquirido com sucesso!");
        pausar();
    }

    // ==========================================
    //  BIBLIOTECA
    // ==========================================
    void telajBiblioteca() {
        cabecalho("MINHA BIBLIOTECA  -  " + nomeLogado);

        string call = "CALL VerBiblioteca(" + to_string(usuarioLogado) + ")";
        if (mysql_query(conn, call.c_str())) { mensagemErro(mysql_error(conn)); pausar(); return; }

        MYSQL_RES* res = mysql_store_result(conn);

        cout << BOLD << CYAN
            << left
            << setw(22) << "  Jogo"
            << setw(16) << "Data Aquisicao"
            << "Descricao\n" << RESET;
        linha();

        int total = 0;
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            // row: usuario_nome, saldo, Jogo_nome, descricao, data_aquisicao
            cout << "  " << setw(20) << (row[2] ? row[2] : "-")
                << setw(16) << (row[4] ? row[4] : "-")
                << (row[3] ? row[3] : "-") << "\n";
            total++;
        }
        mysql_free_result(res);

        // libera resultado extra do CALL
        while (!mysql_next_result(conn)) {
            res = mysql_store_result(conn);
            if (res) mysql_free_result(res);
        }

        if (total == 0) cout << "  (biblioteca vazia)\n";
        linha();
        pausar();
    }

    // ==========================================
    //  PUBLICAR JOGO
    // ==========================================
    void publicarJogo() {
        cabecalho("PUBLICAR JOGO");

        // Mostrar categorias disponiveis
        cout << CYAN << "  Categorias disponiveis:\n" << RESET;
        if (mysql_query(conn, "SELECT id, nome FROM categoria")) {
            mensagemErro(mysql_error(conn)); pausar(); return;
        }
        MYSQL_RES* res = mysql_store_result(conn);
        MYSQL_ROW  row;
        while ((row = mysql_fetch_row(res)))
            cout << "    [" << row[0] << "] " << row[1] << "\n";
        mysql_free_result(res);

        linha();
        string nome = lerString("Nome do jogo: ");
        float preco = lerFloat("Preco (R$): ");
        string descricao = lerString("Descricao: ");
        int idCat = lerInt("ID da categoria: ");

        string call = "CALL AddJogo(" + to_string(usuarioLogado) +
            ",'" + esc(nome) + "'," + to_string(preco) +
            ",'" + esc(descricao) + "'," + to_string(idCat) + ")";

        if (chamarProcedure(call)) mensagemSucesso("Jogo publicado e adicionado a sua biblioteca!");
        pausar();
    }

    // ==========================================
    //  EXCLUIR JOGO
    // ==========================================
    void excluirJogo() {
        cabecalho("EXCLUIR JOGO");

        // Lista apenas jogos do usuario logado
        string sql = "SELECT id, nome, preco FROM jogos WHERE id_publicador=" +
            to_string(usuarioLogado);
        if (mysql_query(conn, sql.c_str())) { mensagemErro(mysql_error(conn)); pausar(); return; }

        MYSQL_RES* res = mysql_store_result(conn);
        MYSQL_ROW  row;
        int total = 0;
        cout << BOLD << CYAN << "  Seus jogos publicados:\n" << RESET;
        while ((row = mysql_fetch_row(res))) {
            cout << "    [" << row[0] << "] " << row[1]
                << "  -  R$" << row[2] << "\n";
            total++;
        }
        mysql_free_result(res);

        if (total == 0) {
            cout << "  Voce nao tem jogos publicados.\n";
            pausar(); return;
        }

        linha();
        int idJogo = lerInt("ID do jogo a excluir (0 para cancelar): ");
        if (idJogo == 0) return;

        string call = "CALL ExcluirJogo(" + to_string(idJogo) + ")";
        if (chamarProcedure(call)) mensagemSucesso("Jogo excluido! (Registro salvo no log)");
        pausar();
    }

    // ==========================================
    //  COMENTAR
    // ==========================================
    void comentarJogo() {
        cabecalho("COMENTAR EM UM JOGO");

        // Mostra comentarios existentes
        cout << CYAN << "  Comentarios recentes:\n" << RESET;
        string sqlCom = "SELECT j.nome, u.nome, c.comentario, c.data_comentario "
            "FROM comentario c "
            "JOIN jogos j ON c.id_jogo=j.id "
            "JOIN usuario u ON c.id_usuario=u.id "
            "ORDER BY c.data_comentario DESC LIMIT 10";
        if (!mysql_query(conn, sqlCom.c_str())) {
            MYSQL_RES* res = mysql_store_result(conn);
            MYSQL_ROW  row;
            while ((row = mysql_fetch_row(res))) {
                cout << "  " << BOLD << (row[0] ? row[0] : "?") << RESET
                    << " - " << (row[1] ? row[1] : "?")
                    << " [" << (row[3] ? row[3] : "") << "]\n"
                    << "    \"" << (row[2] ? row[2] : "") << "\"\n\n";
            }
            mysql_free_result(res);
        }

        linha();
        listarJogosNumerados();

        int idJogo = lerInt("ID do jogo: ");
        string texto = lerString("Seu comentario: ");

        string call = "CALL ComentarJogo(" + to_string(idJogo) +
            "," + to_string(usuarioLogado) +
            ",'" + esc(texto) + "')";

        if (chamarProcedure(call)) mensagemSucesso("Comentario adicionado!");
        pausar();
    }

    // ==========================================
    //  VER TODOS USUARIOS
    // ==========================================
    void verUsuarios() {
        cabecalho("USUARIOS CADASTRADOS");

        if (mysql_query(conn, "SELECT id, nome, email, saldo FROM usuario")) {
            mensagemErro(mysql_error(conn)); pausar(); return;
        }

        MYSQL_RES* res = mysql_store_result(conn);
        cout << BOLD << CYAN
            << left
            << setw(6) << "  ID"
            << setw(22) << "Nome"
            << setw(28) << "Email"
            << "Saldo\n" << RESET;
        linha();

        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            bool sou_eu = (stoi(row[0]) == usuarioLogado);
            if (sou_eu) cout << GREEN;
            cout << "  " << setw(4) << row[0]
                << setw(22) << row[1]
                << setw(28) << row[2]
                << "R$" << (row[3] ? row[3] : "0")
                << (sou_eu ? "  <- voce" : "") << "\n";
            if (sou_eu) cout << RESET;
        }
        mysql_free_result(res);
        linha();
        pausar();
    }

    // ==========================================
    //  LOG DE EXCLUSAO
    // ==========================================
    void logExclusao() {
        cabecalho("LOG DE JOGOS EXCLUIDOS");

        if (mysql_query(conn, "SELECT id_jogo_original, nome, preco, data_exclusao FROM jogo_excluido_log ORDER BY data_exclusao DESC")) {
            mensagemErro(mysql_error(conn)); pausar(); return;
        }

        MYSQL_RES* res = mysql_store_result(conn);
        cout << BOLD << CYAN
            << left
            << setw(8) << "  ID"
            << setw(24) << "Nome"
            << setw(12) << "Preco"
            << "Excluido em\n" << RESET;
        linha();

        int total = 0;
        MYSQL_ROW row;
        while ((row = mysql_fetch_row(res))) {
            cout << "  " << setw(6) << (row[0] ? row[0] : "?")
                << setw(24) << (row[1] ? row[1] : "?")
                << "R$" << setw(10) << (row[2] ? row[2] : "?")
                << (row[3] ? row[3] : "?") << "\n";
            total++;
        }
        mysql_free_result(res);

        if (total == 0) cout << "  (nenhum jogo foi excluido ainda)\n";
        linha();
        pausar();
    }

    // ==========================================
    //  HELPER: lista jogos com ID
    // ==========================================
    void listarJogosNumerados() {
        if (mysql_query(conn, "SELECT id, nome, preco FROM jogos")) return;
        MYSQL_RES* res = mysql_store_result(conn);
        MYSQL_ROW  row;
        cout << CYAN << "  Jogos disponiveis:\n" << RESET;
        while ((row = mysql_fetch_row(res)))
            cout << "    [" << row[0] << "] " << row[1]
            << "  -  R$" << row[2] << "\n";
        mysql_free_result(res);
        linha();
    }
};

// ---------------------------------------------
//  main
// ---------------------------------------------
int main() {
    limparTela();

    // Banner
    cout << BOLD << BLUE
        << "\n  ================================================\n"
        << "  |                                              |\n"
        << "  |   #####  ##### #####  #####  ##  ##         |\n"
        << "  |  ##      ##      ##   ##     ##  ##         |\n"
        << "  |   ####   ####    ##   #####  ######         |\n"
        << "  |      ##  ##      ##   ##     ##  ##         |\n"
        << "  |  #####   #####   ##   #####  ##  ##         |\n"
        << "  |                                              |\n"
        << "  ================================================\n"
        << RESET
        << CYAN << "        Trabalho de Banco de Dados - MySQL\n\n" << RESET;

    SteamDB app;

    if (!app.conectar()) {
        cerr << RED << "Nao foi possivel conectar ao banco de dados.\n" << RESET;
        cin.get();
        return 1;
    }

    cout << GREEN << "  Conexao estabelecida!\n" << RESET;

    app.telaInicial();
    app.desconectar();

    cout << CYAN << "\n  Ate mais! Sessao encerrada.\n\n" << RESET;
    return 0;
}