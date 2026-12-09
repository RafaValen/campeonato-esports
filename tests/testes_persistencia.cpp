#include <cassert>
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <vector>

#include "ArquivoCampeonato.hpp"

// Somente o preparo dos testes manipula bytes diretamente para simular interrupcoes.
// O programa continua acessando arquivos exclusivamente por ArquivoCampeonato.
std::string lerBytesTeste(const std::string& nome) {
    std::ifstream entrada(nome.c_str(), std::ios::binary);
    assert(entrada.is_open());
    std::ostringstream dados;
    dados << entrada.rdbuf();
    assert(!entrada.bad());
    return dados.str();
}

void gravarBytesTeste(const std::string& nome, const std::string& dados) {
    std::ofstream saida(nome.c_str(), std::ios::binary | std::ios::trunc);
    assert(saida.is_open());
    saida << dados;
    saida.close();
    assert(!saida.fail());
}

void limparPersistenciaTeste(const std::string& nome) {
    std::remove(nome.c_str());
    std::remove((nome + ".v0").c_str());
    std::remove((nome + ".v0.ok").c_str());
    std::remove((nome + ".v1").c_str());
    std::remove((nome + ".v1.ok").c_str());
}

std::string confirmacaoTeste(const std::string& dados, const std::string& geracao,
                             unsigned int times, unsigned int partidas) {
    std::uint64_t soma = 14695981039346656037ULL;
    for (std::string::size_type i = 0; i < dados.size(); ++i) {
        soma ^= static_cast<unsigned char>(dados[i]);
        soma *= 1099511628211ULL;
    }
    return "VERSAO;" + geracao + ";" + std::to_string(dados.size()) + ";"
        + std::to_string(times) + ";" + std::to_string(partidas) + ";"
        + std::to_string(soma) + ";FIM\n";
}

std::string mudarCampoTeste(const std::string& linha, int indice,
                            const std::string& valor) {
    std::string::size_type inicio = 0;
    for (int i = 0; i < indice; ++i) {
        inicio = linha.find(';', inicio) + 1;
        assert(inicio != 0);
    }
    const std::string::size_type fim = linha.find(';', inicio);
    assert(fim != std::string::npos);
    return linha.substr(0, inicio) + valor + linha.substr(fim);
}

void compararTimes(const std::vector<Time>& esperado,
                   const std::vector<Time>& recebido) {
    assert(esperado.size() == recebido.size());
    for (std::vector<Time>::size_type i = 0; i < esperado.size(); ++i) {
        assert(esperado[i].getNome() == recebido[i].getNome());
        assert(esperado[i].getChave() == recebido[i].getChave());
        assert(esperado[i].getVitoriasMD3() == recebido[i].getVitoriasMD3());
        assert(esperado[i].getDerrotasMD3() == recebido[i].getDerrotasMD3());
        assert(esperado[i].getJogosGanhos() == recebido[i].getJogosGanhos());
        assert(esperado[i].getJogosPerdidos() == recebido[i].getJogosPerdidos());
        assert(esperado[i].saldoJogos() == recebido[i].saldoJogos());
    }
}

void compararPartidas(const std::vector<Partida>& esperado,
                      const std::vector<Partida>& recebido) {
    assert(esperado.size() == recebido.size());
    for (std::vector<Partida>::size_type i = 0; i < esperado.size(); ++i) {
        assert(esperado[i].getChaveTimeA() == recebido[i].getChaveTimeA());
        assert(esperado[i].getChaveTimeB() == recebido[i].getChaveTimeB());
        assert(esperado[i].getJogosA() == recebido[i].getJogosA());
        assert(esperado[i].getJogosB() == recebido[i].getJogosB());
    }
}

void compararCampeonatos(const Campeonato& esperado, const Campeonato& recebido) {
    compararTimes(esperado.listarTimes(), recebido.listarTimes());
    compararTimes(esperado.classificacao(), recebido.classificacao());
    compararPartidas(esperado.listarPartidas(), recebido.listarPartidas());
    const std::vector<Time> times = esperado.listarTimes();
    for (std::vector<Time>::size_type i = 0; i < times.size(); ++i) {
        std::vector<Partida> historicoEsperado;
        std::vector<Partida> historicoRecebido;
        assert(esperado.historicoTime(times[i].getNome(), historicoEsperado));
        assert(recebido.historicoTime(times[i].getNome(), historicoRecebido));
        compararPartidas(historicoEsperado, historicoRecebido);
    }
}

void testarConteudoInvalido(const std::string& nome, int linha,
                           const Campeonato& original) {
    Campeonato destino = original;
    ArquivoCampeonato arquivo("tests/dados_persistencia/" + nome + ".txt");
    bool lancou = false;
    try {
        arquivo.carregar(destino);
    } catch (const std::exception& e) {
        lancou = true;
        assert(typeid(e) == typeid(std::runtime_error));
        const std::string mensagem = e.what();
        assert(mensagem.find(nome + ".txt") != std::string::npos);
        assert(mensagem.find("linha " + std::to_string(linha) + ":")
               != std::string::npos);
    }
    assert(lancou);
    compararCampeonatos(original, destino);
}

void esperarFalhaArquivo(const ArquivoCampeonato& arquivo, Campeonato& destino,
                         bool salvar) {
    bool lancou = false;
    try {
        if (salvar) {
            arquivo.salvar(destino);
        } else {
            arquivo.carregar(destino);
        }
    } catch (const std::exception& e) {
        lancou = true;
        assert(typeid(e) == typeid(std::runtime_error));
        assert(std::string(e.what()).size() > 0);
    }
    assert(lancou);
}

void testarVersionamento(const Campeonato& original) {
    const std::string nome = "tests/persistencia_temporaria.txt";
    limparPersistenciaTeste(nome);
    ArquivoCampeonato arquivo(nome);
    Campeonato novo = original;
    novo.cadastrarTime("Reserva");
    arquivo.salvar(original); // v0, geracao 1
    const std::string dadosAntigos = lerBytesTeste(nome + ".v0");
    const std::string controleAntigo = lerBytesTeste(nome + ".v0.ok");
    arquivo.salvar(novo); // v1, geracao 2
    const std::string dadosNovos = lerBytesTeste(nome + ".v1");
    const std::string controleNovo = lerBytesTeste(nome + ".v1.ok");
    assert(controleNovo == confirmacaoTeste(dadosNovos, "2", 7, 4));
    Campeonato destino;
    assert(arquivo.carregar(destino));
    compararCampeonatos(novo, destino);
    assert(lerBytesTeste(nome + ".v0") == dadosAntigos);
    assert(lerBytesTeste(nome + ".v0.ok") == controleAntigo);

    // Interrupcao apos invalidar a confirmacao, ate em fronteira de registro.
    assert(std::remove((nome + ".v1.ok").c_str()) == 0);
    gravarBytesTeste(nome + ".v1", "TIME;Alpha\n");
    assert(arquivo.carregar(destino));
    compararCampeonatos(original, destino);
    arquivo.salvar(novo); // Recupera a vaga incompleta sem tocar na copia ativa.
    assert(lerBytesTeste(nome + ".v0") == dadosAntigos);
    assert(arquivo.carregar(destino));
    compararCampeonatos(novo, destino);

    // Confirmacao interrompida e dados truncados com confirmacao antiga.
    gravarBytesTeste(nome + ".v1.ok", controleNovo.substr(0, controleNovo.size() - 2));
    assert(arquivo.carregar(destino));
    compararCampeonatos(original, destino);
    gravarBytesTeste(nome + ".v1.ok", controleNovo);
    gravarBytesTeste(nome + ".v1", "TIME;Alpha\n");
    assert(arquivo.carregar(destino));
    compararCampeonatos(original, destino);

    // Alteracao do mesmo tamanho exige detectar a soma, nao apenas o tamanho.
    std::string adulterados = dadosNovos;
    const std::string::size_type reserva = adulterados.find("Reserva");
    assert(reserva != std::string::npos);
    adulterados[reserva] = 'X';
    gravarBytesTeste(nome + ".v1", adulterados);
    assert(arquivo.carregar(destino));
    compararCampeonatos(original, destino);
    gravarBytesTeste(nome + ".v1", dadosNovos);

    const char* geracoesInvalidas[] = {"0", "-1", "abc", "18446744073709551616"};
    for (int i = 0; i < 4; ++i) {
        gravarBytesTeste(nome + ".v1.ok", mudarCampoTeste(controleNovo, 1, geracoesInvalidas[i]));
        assert(arquivo.carregar(destino));
        compararCampeonatos(original, destino);
    }
    // Tamanho, numero de times, numero de partidas e soma incorretos.
    for (int campo = 2; campo <= 5; ++campo) {
        gravarBytesTeste(nome + ".v1.ok", mudarCampoTeste(controleNovo, campo, "999999"));
        assert(arquivo.carregar(destino));
        compararCampeonatos(original, destino);
    }
    gravarBytesTeste(nome + ".v1.ok", controleNovo + "EXTRA\n");
    assert(arquivo.carregar(destino));
    compararCampeonatos(original, destino);
    // Se as duas confirmacoes falharem, nao aplica nem sobrescreve dados.
    gravarBytesTeste(nome + ".v0.ok", "VERSAO;incompleta\n");
    esperarFalhaArquivo(arquivo, destino, false);
    compararCampeonatos(original, destino);
    esperarFalhaArquivo(arquivo, destino, true);
    assert(lerBytesTeste(nome + ".v0") == dadosAntigos);
    assert(lerBytesTeste(nome + ".v1") == dadosNovos);
    gravarBytesTeste(nome + ".v0.ok", controleAntigo);

    // Mesmo com controle consistente, as regras do campeonato sao obrigatorias.
    const std::string duplicados = "TIME;Alpha\nTIME;ALPHA\n";
    gravarBytesTeste(nome + ".v1", duplicados);
    gravarBytesTeste(nome + ".v1.ok", confirmacaoTeste(duplicados, "2", 2, 0));
    assert(arquivo.carregar(destino));
    compararCampeonatos(original, destino);
    std::cout << "Interrupcoes, tamanho, soma, contagens, geracoes e regras invalidas: fallback correto.\n";

    // Geracao maxima pode ser lida, mas nao pode ser incrementada.
    gravarBytesTeste(nome + ".v1", dadosNovos);
    const std::string limite = std::to_string(std::numeric_limits<std::uint64_t>::max());
    const std::string controleLimite = mudarCampoTeste(controleNovo, 1, limite);
    gravarBytesTeste(nome + ".v1.ok", controleLimite);
    assert(arquivo.carregar(destino));
    compararCampeonatos(novo, destino);
    esperarFalhaArquivo(arquivo, destino, true);
    assert(lerBytesTeste(nome + ".v0") == dadosAntigos);
    assert(lerBytesTeste(nome + ".v0.ok") == controleAntigo);
    assert(lerBytesTeste(nome + ".v1") == dadosNovos);
    assert(lerBytesTeste(nome + ".v1.ok") == controleLimite);

    // Empate com conteudos diferentes e recusado, sem escolher arbitrariamente.
    gravarBytesTeste(nome + ".v1.ok", mudarCampoTeste(controleNovo, 1, "1"));
    destino = original;
    esperarFalhaArquivo(arquivo, destino, false);
    compararCampeonatos(original, destino);
    esperarFalhaArquivo(arquivo, destino, true);
    assert(lerBytesTeste(nome + ".v0.ok") == controleAntigo);
    // Empate com dados identicos e recuperavel.
    gravarBytesTeste(nome + ".v1", dadosAntigos);
    gravarBytesTeste(nome + ".v1.ok", controleAntigo);
    assert(arquivo.carregar(destino));
    compararCampeonatos(original, destino);
    arquivo.salvar(novo); // v1 geracao 2
    arquivo.salvar(original); // v0 geracao 3: maior geracao nao depende da vaga.
    assert(arquivo.carregar(destino));
    compararCampeonatos(original, destino);
    assert(std::remove((nome + ".v0.ok").c_str()) == 0);
    assert(arquivo.carregar(destino)); // Recupera v1 se a confirmacao de v0 faltar.
    compararCampeonatos(novo, destino);
    arquivo.salvar(original);
    assert(arquivo.carregar(destino));
    compararCampeonatos(original, destino);
    std::cout << "Alternancia, desempate e limite de geracao sem destruir copias validas: OK.\n";

    // Migra arquivo antigo CRLF sem mudar um unico byte dele.
    limparPersistenciaTeste(nome);
    std::string legado;
    for (std::string::size_type i = 0; i < dadosAntigos.size(); ++i) {
        if (dadosAntigos[i] == '\n') {
            legado += '\r';
        }
        legado += dadosAntigos[i];
    }
    gravarBytesTeste(nome, legado);
    assert(arquivo.carregar(destino));
    compararCampeonatos(original, destino);
    arquivo.salvar(novo);
    assert(lerBytesTeste(nome) == legado);
    assert(arquivo.carregar(destino));
    compararCampeonatos(novo, destino);
    gravarBytesTeste(nome + ".v0", "TIME;Truncado\n");
    assert(arquivo.carregar(destino));
    compararCampeonatos(original, destino);
    arquivo.salvar(novo);
    assert(lerBytesTeste(nome) == legado);
    std::cout << "Migracao CRLF, prioridade da versao nova e fallback ao legado sem altera-lo: OK.\n";

    // Restos de um primeiro salvamento nao sao confundidos com ausencia total.
    limparPersistenciaTeste(nome);
    gravarBytesTeste(nome + ".v0", "TIME;Alpha\n");
    destino = original;
    esperarFalhaArquivo(arquivo, destino, false);
    compararCampeonatos(original, destino);
    esperarFalhaArquivo(arquivo, destino, true);
    assert(lerBytesTeste(nome + ".v0") == "TIME;Alpha\n");
    limparPersistenciaTeste(nome);
    gravarBytesTeste(nome + ".v1.ok", controleNovo);
    esperarFalhaArquivo(arquivo, destino, false);
    compararCampeonatos(original, destino);
    limparPersistenciaTeste(nome);

    // Vetor de referencia FNV-1a calculado independentemente do escritor C++.
    gravarBytesTeste(nome + ".v0", "TIME;Alpha\n");
    gravarBytesTeste(nome + ".v0.ok", "VERSAO;1;11;1;0;"
        + std::to_string(0xee8d25003ecb05ebULL) + ";FIM\n");
    assert(arquivo.carregar(destino));
    Campeonato simples;
    simples.cadastrarTime("Alpha");
    compararCampeonatos(simples, destino);
    limparPersistenciaTeste(nome);

    // Referencia com caminho inacessivel: salvar deve recusar antes de reutilizar.
    const std::string bloqueado = "tests/dados_persistencia/bloqueio";
    gravarBytesTeste(bloqueado + ".v0", dadosAntigos);
    gravarBytesTeste(bloqueado + ".v0.ok", controleAntigo);
    ArquivoCampeonato arquivoBloqueado(bloqueado);
    assert(arquivoBloqueado.carregar(destino));
    compararCampeonatos(original, destino);
    esperarFalhaArquivo(arquivoBloqueado, novo, true);
    assert(lerBytesTeste(bloqueado + ".v0") == dadosAntigos);
    assert(lerBytesTeste(bloqueado + ".v0.ok") == controleAntigo);
    assert(arquivoBloqueado.carregar(destino));
    compararCampeonatos(original, destino);
    assert(std::remove((bloqueado + ".v0").c_str()) == 0);
    assert(std::remove((bloqueado + ".v0.ok").c_str()) == 0);
    std::cout << "Nenhuma copia recuperavel gera erro; falha de salvamento preserva dados anteriores: OK.\n";
}

int main() {
    // Caminho reservado para estes testes; nunca usa campeonato.txt do usuario.
    const char* caminho = "tests/persistencia_temporaria.txt";
    limparPersistenciaTeste(caminho);
    ArquivoCampeonato arquivo(caminho);

    Campeonato destino;
    destino.cadastrarTime("Anterior");
    assert(!arquivo.carregar(destino));
    assert(destino.listarTimes().empty());
    assert(destino.listarPartidas().empty());
    std::cout << "Arquivo inexistente: campeonato vazio, sem excecao.\n";

    Campeonato original;
    const std::string especial = "Equipe; A\\n\\Base\nLinha\rFinal Á";
    original.cadastrarTime("  Alpha  ");
    original.cadastrarTime("Beta");
    original.cadastrarTime("Team Gamma");
    original.cadastrarTime("Delta");
    original.cadastrarTime(especial);
    original.cadastrarTime("Sem partidas");
    original.registrarPartida("Alpha", "Beta", 2, 1);
    original.registrarPartida("Team Gamma", "Alpha", 0, 2);
    original.registrarPartida(especial, "Beta", 1, 2);
    original.registrarPartida("Delta", especial, 2, 0);

    arquivo.salvar(original);
    assert(arquivo.carregar(destino));
    compararCampeonatos(original, destino);
    assert(arquivo.carregar(destino));
    compararCampeonatos(original, destino);
    bool confrontoRepetido = false;
    try {
        destino.registrarPartida("BETA", "alpha", 2, 0);
    } catch (const std::exception& e) {
        confrontoRepetido = true;
        assert(typeid(e) == typeid(std::invalid_argument));
    }
    assert(confrontoRepetido);
    compararCampeonatos(original, destino);
    std::cout << "Ida e volta: nomes, escapes, quatro placares, estatisticas, "
                 "classificacao e historicos preservados.\n";
    std::cout << "Carga repetida nao acumula dados; confronto invertido continua bloqueado.\n";

    // Um arquivo escrito manualmente tambem deve respeitar os escapes definidos.
    ArquivoCampeonato conhecido("tests/dados_persistencia/valido.txt");
    Campeonato manual;
    assert(conhecido.carregar(manual));
    Time encontrado("", "");
    assert(manual.consultarTime("Alpha; Academy\\Base", encontrado));
    assert(encontrado.getNome() == "Alpha; Academy\\Base");
    assert(encontrado.getVitoriasMD3() == 1);
    assert(encontrado.getJogosGanhos() == 2);
    assert(encontrado.getJogosPerdidos() == 1);
    assert(manual.consultarTime("Beta\nLinha\rFim", encontrado));
    assert(encontrado.getNome() == "Beta\nLinha\rFim");
    assert(encontrado.getDerrotasMD3() == 1);
    std::cout << "Formato de referencia e escapes carregados corretamente.\n";

    Campeonato vazio;
    arquivo.salvar(vazio);
    assert(arquivo.carregar(destino));
    compararCampeonatos(vazio, destino);
    arquivo.salvar(manual);
    assert(arquivo.carregar(destino));
    compararCampeonatos(manual, destino);
    std::cout << "Arquivo vazio e sobrescrita completa sem registros antigos: OK.\n";

    testarConteudoInvalido("duplicado", 2, original);
    testarConteudoInvalido("nome_vazio", 1, original);
    testarConteudoInvalido("escape_desconhecido", 1, original);
    testarConteudoInvalido("escape_incompleto", 1, original);
    testarConteudoInvalido("campos", 3, original);
    testarConteudoInvalido("numero", 3, original);
    testarConteudoInvalido("overflow", 3, original);
    testarConteudoInvalido("placar", 3, original);
    testarConteudoInvalido("time_inexistente", 2, original);
    testarConteudoInvalido("mesmo_time", 2, original);
    testarConteudoInvalido("repetido", 4, original);
    testarConteudoInvalido("ordem", 4, original);
    testarConteudoInvalido("tipo", 2, original);
    std::cout << "13 arquivos invalidos: runtime_error com linha, sem carga parcial.\n";

    // Um diretorio nao e um arquivo de dados e nao deve ser tratado como ausente.
    ArquivoCampeonato inacessivel("tests/dados_persistencia");
    bool erroLeitura = false;
    destino = original;
    try {
        inacessivel.carregar(destino);
    } catch (const std::exception& e) {
        erroLeitura = true;
        assert(typeid(e) == typeid(std::runtime_error));
    }
    assert(erroLeitura);
    compararCampeonatos(original, destino);
    bool erroEscrita = false;
    try {
        inacessivel.salvar(original);
    } catch (const std::exception& e) {
        erroEscrita = true;
        assert(typeid(e) == typeid(std::runtime_error));
    }
    assert(erroEscrita);
    std::cout << "Falhas de leitura e escrita sinalizadas por runtime_error.\n";

    limparPersistenciaTeste(caminho);
    testarVersionamento(original);
    std::cout << "Todos os testes de persistencia passaram.\n";
    return 0;
}
