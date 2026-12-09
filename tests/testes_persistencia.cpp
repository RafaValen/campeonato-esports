#include <cassert>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "ArquivoCampeonato.hpp"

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
    } catch (const std::runtime_error& erro) {
        lancou = true;
        const std::string mensagem = erro.what();
        assert(mensagem.find(nome + ".txt") != std::string::npos);
        assert(mensagem.find("linha " + std::to_string(linha) + ":")
               != std::string::npos);
    }
    assert(lancou);
    compararCampeonatos(original, destino);
}

int main() {
    // Caminho reservado para estes testes; nunca usa campeonato.txt do usuario.
    const char* caminho = "tests/persistencia_temporaria.txt";
    std::remove(caminho);
    ArquivoCampeonato arquivo(caminho);

    Campeonato destino;
    assert(destino.cadastrarTime("Anterior"));
    assert(!arquivo.carregar(destino));
    assert(destino.listarTimes().empty());
    assert(destino.listarPartidas().empty());
    std::cout << "Arquivo inexistente: campeonato vazio, sem excecao.\n";

    Campeonato original;
    const std::string especial = "Equipe; A\\n\\Base\nLinha\rFinal Á";
    assert(original.cadastrarTime("  Alpha  "));
    assert(original.cadastrarTime("Beta"));
    assert(original.cadastrarTime("Team Gamma"));
    assert(original.cadastrarTime("Delta"));
    assert(original.cadastrarTime(especial));
    assert(original.cadastrarTime("Sem partidas"));
    assert(original.registrarPartida("Alpha", "Beta", 2, 1) == SUCESSO);
    assert(original.registrarPartida("Team Gamma", "Alpha", 0, 2) == SUCESSO);
    assert(original.registrarPartida(especial, "Beta", 1, 2) == SUCESSO);
    assert(original.registrarPartida("Delta", especial, 2, 0) == SUCESSO);

    arquivo.salvar(original);
    assert(arquivo.carregar(destino));
    compararCampeonatos(original, destino);
    assert(arquivo.carregar(destino));
    compararCampeonatos(original, destino);
    assert(destino.registrarPartida("BETA", "alpha", 2, 0) == CONFRONTO_REPETIDO);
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
    } catch (const std::runtime_error&) {
        erroLeitura = true;
    }
    assert(erroLeitura);
    compararCampeonatos(original, destino);
    bool erroEscrita = false;
    try {
        inacessivel.salvar(original);
    } catch (const std::runtime_error&) {
        erroEscrita = true;
    }
    assert(erroEscrita);
    std::cout << "Falhas de leitura e escrita sinalizadas por runtime_error.\n";

    assert(std::remove(caminho) == 0);
    std::cout << "Todos os testes de persistencia passaram.\n";
    return 0;
}
