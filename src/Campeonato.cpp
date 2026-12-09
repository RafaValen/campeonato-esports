#include "Campeonato.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

std::pair<std::string, std::string> Campeonato::montarChaveConfronto(
    const std::string& chaveA, const std::string& chaveB) {
    if (chaveA < chaveB) {
        return std::make_pair(chaveA, chaveB);
    }
    return std::make_pair(chaveB, chaveA);
}

std::string Campeonato::removerEspacosExtremos(const std::string& nome) {
    const std::string::size_type inicio = nome.find_first_not_of(' ');
    if (inicio == std::string::npos) {
        return "";
    }

    const std::string::size_type fim = nome.find_last_not_of(' ');
    return nome.substr(inicio, fim - inicio + 1);
}

std::string Campeonato::padronizarNome(const std::string& nome) {
    std::string chave = removerEspacosExtremos(nome);
    for (std::string::size_type i = 0; i < chave.size(); ++i) {
        if (chave[i] >= 'A' && chave[i] <= 'Z') {
            chave[i] = static_cast<char>(chave[i] - 'A' + 'a');
        }
    }
    return chave;
}

std::string Campeonato::erroCadastroTime(const std::string& nome) const {
    const std::string chave = padronizarNome(nome);
    if (chave.empty()) {
        return "nome vazio ou apenas espacos nao e permitido.";
    }
    if (times.find(chave) != times.end()) {
        return "time ja cadastrado.";
    }
    return "";
}

void Campeonato::cadastrarTime(const std::string& nome) {
    const std::string erro = erroCadastroTime(nome);
    if (!erro.empty()) {
        throw std::invalid_argument(erro);
    }
    const std::string nomeLimpo = removerEspacosExtremos(nome);
    const std::string chave = padronizarNome(nomeLimpo);
    // insert nao substitui um time que ja tenha a mesma chave.
    times.insert(std::make_pair(chave, Time(nomeLimpo, chave)));
}

bool Campeonato::consultarTime(const std::string& nome, Time& timeEncontrado) const {
    const std::string chave = padronizarNome(nome);
    const std::map<std::string, Time>::const_iterator it = times.find(chave);
    if (it == times.end()) {
        return false;
    }

    timeEncontrado = it->second;
    return true;
}

std::vector<Time> Campeonato::listarTimes() const {
    std::vector<Time> lista;
    for (std::map<std::string, Time>::const_iterator it = times.begin();
         it != times.end(); ++it) {
        lista.push_back(it->second);
    }
    return lista;
}

std::vector<Time> Campeonato::classificacao() const {
    std::vector<Time> tabela = listarTimes();
    std::sort(tabela.begin(), tabela.end());
    return tabela;
}

std::string Campeonato::erroRegistroPartida(const std::string& nomeA,
                                          const std::string& nomeB,
                                          int jogosA, int jogosB) const {
    const std::string chaveA = padronizarNome(nomeA);
    const std::string chaveB = padronizarNome(nomeB);
    std::map<std::string, Time>::const_iterator timeA = times.find(chaveA);
    std::map<std::string, Time>::const_iterator timeB = times.find(chaveB);

    if (timeA == times.end() || timeB == times.end()) {
        return "um ou ambos os times nao estao cadastrados.";
    }
    if (chaveA == chaveB) {
        return "um time nao pode jogar contra ele mesmo.";
    }
    if (!Partida::placarValido(jogosA, jogosB)) {
        return "placar invalido. Use 2x0, 2x1, 0x2 ou 1x2.";
    }

    const std::pair<std::string, std::string> confronto =
        montarChaveConfronto(chaveA, chaveB);
    if (confrontos.find(confronto) != confrontos.end()) {
        return "confronto ja realizado, mesmo na ordem invertida.";
    }
    return "";
}

void Campeonato::registrarPartida(const std::string& nomeA,
                                 const std::string& nomeB,
                                 int jogosA, int jogosB) {
    const std::string erro = erroRegistroPartida(nomeA, nomeB, jogosA, jogosB);
    if (!erro.empty()) {
        throw std::invalid_argument(erro);
    }
    const std::string chaveA = padronizarNome(nomeA);
    const std::string chaveB = padronizarNome(nomeB);
    std::map<std::string, Time>::iterator timeA = times.find(chaveA);
    std::map<std::string, Time>::iterator timeB = times.find(chaveB);
    const std::pair<std::string, std::string> confronto =
        montarChaveConfronto(chaveA, chaveB);
    // Nenhum dado e alterado antes de todas as validacoes acima.
    partidas.push_back(Partida(chaveA, chaveB, jogosA, jogosB));
    confrontos.insert(confronto);
    timeA->second.registrarResultado(jogosA, jogosB);
    timeB->second.registrarResultado(jogosB, jogosA);
}

std::vector<Partida> Campeonato::listarPartidas() const {
    return partidas;
}

bool Campeonato::historicoTime(const std::string& nome,
                              std::vector<Partida>& partidasEncontradas) const {
    const std::string chave = padronizarNome(nome);
    partidasEncontradas.clear();
    if (times.find(chave) == times.end()) {
        return false;
    }

    for (std::vector<Partida>::const_iterator it = partidas.begin();
         it != partidas.end(); ++it) {
        if (it->envolveTime(chave)) {
            partidasEncontradas.push_back(*it);
        }
    }
    return true;
}
