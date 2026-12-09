# Gerenciador de Campeonatos de Esports

Sistema desenvolvido em C++11 para gerenciar um campeonato de esports com partidas MD3 (melhor de três). O programa permite cadastrar equipes, registrar resultados, consultar o histórico de partidas e visualizar a classificação do campeonato.

Atividade da Unidade 2 de Linguagem de Programação I. Leia `ENUNCIADO.md`
antes de começar.

O sistema organiza campeonatos de esports, registrando partidas e resultados para gerar a classificação dos times.

## Arquivos

```text
.
├── AGENTS.md       regras que a IA lê antes de cada pedido
├── DESCRICAO.md    a descrição do sistema, escrita por você
├── ENUNCIADO.md    a atividade
├── PLANO.md        o plano feito com a IA (criado na etapa 3)
├── README.md       este arquivo
├── exemplos/       arquivos de entrada para testar
├── include/        um .hpp por classe
└── src/            um .cpp por classe, mais a interface
```

## Compilar e executar

O programa usa C++11 e somente a biblioteca padrão. `src/*.cpp` inclui as
quatro classes (incluindo `ArquivoCampeonato`), `src/Interface.cpp` e o ponto
de entrada `src/main.cpp`.
Os dados são carregados automaticamente de `campeonato.txt` ao iniciar e
salvos ao sair pela opção 0 ou pelo fim da entrada. O caminho é relativo ao
diretório de execução, não ao diretório do executável.

```bash
g++ -std=c++11 -Wall -Wextra src/*.cpp -Iinclude -o sistema
./sistema
```

Menu: 1 cadastrar time, 2 listar times, 3 registrar MD3, 4 listar partidas,
5 classificação, 6 histórico, 0 sair. Digite cada nome ou número em uma linha.
No registro de MD3, informe os nomes A e B e depois os jogos ganhos por A e B
separadamente (por exemplo, `2` e `1`, não `2x1`). Nomes aceitam espaços;
a comparação ignora maiúsculas/minúsculas de A a Z e espaços nas extremidades,
sem tratamento especial de acentos. Entradas numéricas inválidas permitem
nova tentativa; fim da entrada encerra sem registrar uma MD3 incompleta.

### Persistência em texto

Somente `ArquivoCampeonato` lê e escreve os arquivos. `carregar()` retorna
`true` ao carregar e `false` se o arquivo não existir, deixando o campeonato
vazio nesse caso. Falhas de leitura, escrita ou conteúdo inválido lançam
`std::runtime_error`; a interface apresenta a mensagem. Uma falha de carga
encerra antes do menu, sem sobrescrever o arquivo. A carga usa um campeonato
temporário e só substitui os dados após validar todo o arquivo.

O formato tem um registro por linha e campos separados por `;`:

```text
TIME;Alpha
TIME;Beta
PARTIDA;alpha;beta;2;1
```

Os registros `TIME;nome` vêm antes de `PARTIDA;chaveA;chaveB;jogosA;jogosB`.
Os nomes preservam a grafia cadastrada; as partidas guardam somente as chaves
padronizadas, na ordem de registro. As estatísticas e o controle de confrontos
são reconstruídos por `cadastrarTime()` e `registrarPartida()`, mantendo a
classificação e os históricos sem duplicar estatísticas no arquivo.

Nos textos, `\\` representa uma barra invertida, `\;` um ponto e vírgula,
`\n` uma quebra de linha e `\r` um retorno de carro. Escapes desconhecidos,
campos incorretos e registros que violem as regras do campeonato são rejeitados
com o número da linha. Um arquivo vazio representa um campeonato vazio.

O salvamento sobrescreve o estado completo e verifica escrita e fechamento.
Não há garantia de recuperação em queda de energia ou encerramento forçado,
nem de preservação do arquivo anterior se a escrita falhar no meio.
O arquivo `/campeonato.txt` é ignorado pelo Git.

### Testes das classes

Todos os testes das etapas 1 a 6 foram preservados em `tests/testes.cpp`.
Compile separadamente, sem `src/main.cpp`, para não duplicar o ponto de entrada.
Não use `-DNDEBUG`, pois os testes usam `assert`.

```bash
g++ -std=c++11 -Wall -Wextra tests/testes.cpp src/Time.cpp src/Partida.cpp src/Campeonato.cpp -Iinclude -o testes
./testes
```

### Testes de persistência

Execute a partir da raiz do projeto:

```bash
g++ -std=c++11 -Wall -Wextra tests/testes_persistencia.cpp src/Time.cpp src/Partida.cpp src/Campeonato.cpp src/ArquivoCampeonato.cpp -Iinclude -o testes_persistencia
./testes_persistencia
```

No PowerShell, execute `.\testes_persistencia.exe`. Os testes cobrem carga
e salvamento, escapes, arquivo ausente/vazio, estatísticas, classificação,
históricos, confronto repetido e falhas com `std::runtime_error` sem carga
parcial. `tests/dados_persistencia/` contém os arquivos de referência, inclusive
os propositalmente inválidos. O caminho `tests/persistencia_temporaria.txt`
é reservado aos testes: é removido no início e no final e ignorado pelo Git.
Os testes não usam nem alteram o `campeonato.txt` do usuário.

### Exemplos do menu

- `exemplos/normal.txt`: todas as opções, Alpha 2x1 Beta, classificação,
  histórico e time sem partidas; inclui nomes com espaços.
- `exemplos/erros.txt`: listas vazias, nome inválido, duplicado, time
  inexistente, mesmo time, placares inválidos, confronto invertido repetido,
  opção inexistente, letras, número com sufixo e inteiro fora do alcance.
- `exemplos/fim_entrada.txt`: fim da entrada no meio de uma MD3.

Cada exemplo pressupõe um campeonato inicialmente vazio. Execute cada um
em um diretório separado sem `campeonato.txt`, usando caminhos absolutos para
o executável e a entrada, para não misturar os dados nem apagar dados pessoais.
Os comandos abaixo pressupõem que não exista um `campeonato.txt` anterior
antes de cada execução.

No Bash ou Prompt de Comando, use redirecionamento:

```bash
./sistema < exemplos/normal.txt
./sistema < exemplos/erros.txt
./sistema < exemplos/fim_entrada.txt
```

No PowerShell do Windows:

```powershell
.\sistema.exe
.\testes.exe
cmd /c "sistema.exe < exemplos\normal.txt"
cmd /c "sistema.exe < exemplos\erros.txt"
cmd /c "sistema.exe < exemplos\fim_entrada.txt"
```

## Onde uso a STL

No projeto, utilizei quatro ferramentas da STL:

- **map:** : Classe Campeonato , no cadastro e consulta ; Para armazenar os times e acessar seus dados pesquisando pelo nome ; Escolhi usar o map porque ele permite encontrar os dados de um time pelo nome, sem precisar percorrer uma lista inteira como aconteceria com um vector.
 - **set:**  Classe Campeonato, em registrarPartida() ; Para garantir que não haja repetição de confrontos entre os mesmos times ; Usei o set para controlar os confrontos já realizados, porque ele não permite elementos repetidos. Assim, fica mais fácil impedir que dois times se enfrentem novamente.
 - **vector:**  Classe Campeonato, em listarPartidas(), historicoTime() e classificacao() ; Para armazenar as partidas e organizar os dados usados nas consultas de histórico e classificação ; Escolhi o vector para armazenar as partidas porque precisava manter uma sequência de resultados e percorrê-la para consultar os históricos. Também usei um vector de times para montar a classificação, pois ele pode ser ordenado com o sort.
- **sort:** Método Campeonato::classificacao() ; Para ordenar os times na classificação do campeonato, considerando as vitórias, o saldo de jogos e os critérios de desempate.

## Como usei a IA

Escreva com as suas palavras:

- Modelo usado: GPT 6.1 Sol (OpenCode)
- Um pedido que deu certo, e por que você acha que deu certo: Implementar a classificação do campeonato utilizando std::sort e operator<. Acredito que deu certo porque o pedido especificava os critérios de classificação, os arquivos que deveriam ser alterados e os testes necessários. A implementação compilou e passou nos testes.
- Um pedido que deu errado, o que veio errado e como você mudou o pedido:  Quando pedi ao OpenCode para criar o planejamento, ele apresentou o conteúdo, mas não criou diretamente o arquivo PLANO.md, porque havia uma instrução no projeto impedindo a edição de arquivos durante pedidos de planejamento. Para resolver, copiei o planejamento gerado e coloquei manualmente no arquivo.
- Uma coisa que a IA sugeriu e você recusou, e por quê: Durante o desenvolvimento, mantive a decisão de não adicionar funcionalidades além das previstas no planejamento, como interface gráfica ou armazenamento permanente dos resultados. Preferi manter o programa no terminal, com foco nos requisitos da atividade e na utilização da STL.
