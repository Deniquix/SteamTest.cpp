# TrabalhoSteam — C++ + MySQL

Sistema inspirado na Steam, desenvolvido como trabalho de Banco de Dados, conectando C++ com MySQL via MySQL Connector/C.

---

## Requisitos

- Visual Studio 2022
- MySQL Server instalado e rodando
- MySQL Connector/C 6.1 instalado

---

## Configuração do Projeto no Visual Studio

Após abrir o `Project1.sln`, clique com botão direito no projeto no **Gerenciador de Soluções** → **Propriedades** e configure:

### 1. C/C++ → Geral → Diretórios de Inclusão Adicionais
```
C:\Program Files\MySQL\MySQL Connector C 6.1\include
```

### 2. Vinculador → Geral → Diretórios de Biblioteca Adicionais
```
C:\Program Files\MySQL\MySQL Connector C 6.1\lib
```

### 3. Vinculador → Entrada → Dependências Adicionais
```
libmysql.lib
```

> **Atenção:** Essas configurações se perdem se você mover a pasta do projeto. Sempre refaça esse passo após mover.

---

## Configuração do Banco de Dados

1. Abra o MySQL Workbench ou o terminal do MySQL
2. Execute primeiro o arquivo `BDMySQLSteam.sql` para criar o schema e as tabelas
3. Depois execute o arquivo `Funcoes_Procedure_Triggers_BDMySQLSteam.sql` para criar as procedures, views e triggers

As credenciais de conexão estão no topo do `steam.cpp`:

```cpp
const char* DB_HOST = "localhost";
const char* DB_USER = "root";
const char* DB_PASS = "2004";
const char* DB_NAME = "TrabalhoSteam";
const int   DB_PORT = 3306;
```

---

## Compilar e Rodar

1. Abra o `Project1.sln` no Visual Studio
2. Certifique-se que a plataforma está em **x64** (canto superior)
3. Pressione `Ctrl+Shift+B` para compilar
4. Pressione `F5` para rodar

---

## DLL necessária

Após compilar, copie o arquivo `libmysql.dll` para a pasta do executável:

```
C:\Program Files\MySQL\MySQL Connector C 6.1\lib\libmysql.dll
```

Cole em:

```
x64\Debug\libmysql.dll
```

> **Importante:** Se você mover o `.exe` para outro lugar, leve a `libmysql.dll` junto. Sem ela o programa fecha imediatamente ao abrir.

---

## Funcionalidades

| Opção | Descrição |
|-------|-----------|
| Login | Autentica com email e senha |
| Criar Conta | Cadastra novo usuário (valida o @ no email) |
| Loja | Lista todos os jogos disponíveis |
| Comprar Jogo | Desconta saldo e adiciona à biblioteca |
| Minha Biblioteca | Lista os jogos do usuário logado |
| Publicar Jogo | Cadastra um novo jogo na loja |
| Excluir Jogo | Remove um jogo publicado pelo próprio usuário |
| Comentar | Comenta em jogos que você possui |
| Ver Usuários | Lista todos os usuários cadastrados |
| Log de Exclusões | Histórico de jogos excluídos |

---

## Estrutura dos Arquivos

```
projeto/
├── steam.cpp                              # Código principal C++
├── BDMySQLSteam.sql                       # Schema, tabelas e dados iniciais
├── Funcoes_Procedure_Triggers_...sql      # Procedures, views e triggers
└── README.md                              # Este arquivo
```

---

## Observações

- Nunca mova apenas o `.exe` sem a `libmysql.dll`
- Sempre abra o projeto pelo `Project1.sln`, não abrindo o `.cpp` diretamente
- Se mudar de lugar a pasta do projeto, recompile com `Ctrl+Shift+B` e refaça as configurações de inclusão do MySQL nas propriedades do projeto
