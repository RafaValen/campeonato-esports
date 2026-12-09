# Cenários do Passo 3

Os cenários reutilizam as entradas existentes. Cada nome ou número ocupa uma
linha; não acrescente comentários aos arquivos de entrada.

## 1. Entradas inválidas e recuperação — `erros.txt`

O cenário testa texto no menu e no placar, opção inexistente, nome vazio,
cadastro duplicado (`Alpha` e `ALPHA`), times inválidos e placares MD3
inválidos (`3x0`, `1x1` e `-1x2`). Também testa número com sufixo e inteiro
fora do alcance.

Depois dos erros, registra **Alpha 2x1 Beta**, lista a partida, rejeita o
confronto invertido repetido e consulta a classificação e o histórico de Beta.

**Resultado esperado:** mensagens de erro sem encerrar o programa; nova
tentativa nas entradas numéricas inválidas; uma única partida registrada;
Alpha com uma vitória MD3, Beta com uma derrota e histórico com o placar 2x1.

## 2. Início sem arquivo de dados — `normal.txt`

Execute em um diretório novo, sem `campeonato.txt`, versões ou confirmações. As três primeiras opções
consultam times, partidas e classificação antes de qualquer cadastro.

**Resultado esperado inicialmente:**

```text
Nenhum time cadastrado.
Nenhuma partida registrada.
Classificacao vazia: nenhum time cadastrado.
```

O restante do cenário cadastra Alpha, Beta e Team Gamma, registra
**Alpha 2x1 Beta** e consulta os dados. O histórico de Team Gamma deve estar
vazio. Ao sair, deve existir um `campeonato.txt.v0`, acompanhado de
`campeonato.txt.v0.ok` com geração 1. O conteúdo dos dados deve ser:

```text
TIME;Alpha
TIME;Beta
TIME;Team Gamma
PARTIDA;alpha;beta;2;1
```

## Como executar no PowerShell

Na raiz do projeto, compile conforme o README principal:

```powershell
g++ -std=c++11 -Wall -Wextra src/*.cpp -Iinclude -o sistema
```

Defina esta função, ainda na raiz. Cada chamada cria um diretório temporário
novo, garantindo a ausência inicial de todos os arquivos de persistência e preservando os dados
do projeto. Execute a mesma preparação para os dois cenários, pois `erros.txt`
também pressupõe um campeonato inicialmente vazio.

```powershell
$raiz = (Get-Location).Path

function Executar-Cenario($nome) {
    $pasta = Join-Path $env:TEMP ("esports-" + $nome + "-" + [guid]::NewGuid())
    New-Item -ItemType Directory -Path $pasta | Out-Null
    $saida = Join-Path $pasta "saida.txt"
    $processo = Start-Process -FilePath (Join-Path $raiz "sistema.exe") `
        -WorkingDirectory $pasta `
        -RedirectStandardInput (Join-Path $raiz ("exemplos/" + $nome + ".txt")) `
        -RedirectStandardOutput $saida -Wait -PassThru
    Get-Content $saida
    Write-Output "Codigo de saida: $($processo.ExitCode)"
    Write-Output "Dados salvos em: $pasta"
    Get-Content (Join-Path $pasta "campeonato.txt.v0")
    Get-Content (Join-Path $pasta "campeonato.txt.v0.ok")
}
```

Execute cada cenário:

```powershell
# Cenário 1: erros seguidos de operações válidas.
Executar-Cenario "erros"

# Cenário 2: início vazio sem arquivo, cadastro e salvamento.
Executar-Cenario "normal"
```

As saídas são apresentadas para conferência dos resultados esperados acima.
Os diretórios temporários e os logs são mantidos para consulta.

`fim_entrada.txt` permanece disponível como teste adicional de encerramento
no meio de uma MD3, sem registrar uma partida incompleta.
