#include "ArquivoCampeonato.hpp"

#include <cerrno>
#include <fstream>
#include <sstream>
#include <stdexcept>

ArquivoCampeonato::ArquivoCampeonato(const std::string& caminho)
    : caminho(caminho) {
}

std::string ArquivoCampeonato::escapar(const std::string& texto) {
    std::string resultado;
    for (std::string::size_type i = 0; i < texto.size(); ++i) {
        switch (texto[i]) {
        case '\\': resultado += "\\\\"; break;
        case ';': resultado += "\\;"; break;
        case '\n': resultado += "\\n"; break;
        case '\r': resultado += "\\r"; break;
        default: resultado += texto[i]; break;
        }
    }
    return resultado;
}

std::vector<std::string> ArquivoCampeonato::separarCampos(const std::string& linha) {
    std::vector<std::string> campos;
    std::string campo;
    for (std::string::size_type i = 0; i < linha.size(); ++i) {
        if (linha[i] == ';') {
            campos.push_back(campo);
            campo.clear();
        } else if (linha[i] == '\\') {
            ++i;
            if (i == linha.size()) {
                throw std::runtime_error("Escape incompleto.");
            }
            switch (linha[i]) {
            case '\\': campo += '\\'; break;
            case ';': campo += ';'; break;
            case 'n': campo += '\n'; break;
            case 'r': campo += '\r'; break;
            default: throw std::runtime_error("Escape desconhecido.");
            }
        } else {
            campo += linha[i];
        }
    }
    campos.push_back(campo);
    return campos;
}

int ArquivoCampeonato::lerInteiro(const std::string& texto) {
    std::istringstream entrada(texto);
    int numero;
    char sobra;
    if (!(entrada >> numero) || (entrada >> sobra)) {
        throw std::runtime_error("Placar deve conter somente um inteiro valido.");
    }
    return numero;
}

bool ArquivoCampeonato::carregar(Campeonato& campeonato) const {
    errno = 0;
    std::ifstream entrada(caminho.c_str());
    if (!entrada.is_open()) {
        if (errno == ENOENT) {
            campeonato = Campeonato();
            return false;
        }
        throw std::runtime_error("Nao foi possivel abrir para leitura: " + caminho);
    }

    Campeonato temporario;
    std::string linha;
    unsigned long numeroLinha = 0;
    bool iniciouPartidas = false;
    while (std::getline(entrada, linha)) {
        ++numeroLinha;
        // Aceita tambem arquivos com fim de linha CRLF em outros sistemas.
        if (!linha.empty() && linha[linha.size() - 1] == '\r') {
            linha.erase(linha.size() - 1);
        }
        try {
            const std::vector<std::string> campos = separarCampos(linha);
            if (campos[0] == "TIME") {
                if (campos.size() != 2 || iniciouPartidas) {
                    throw std::runtime_error("Registro TIME invalido ou fora de ordem.");
                }
                if (!temporario.cadastrarTime(campos[1])) {
                    throw std::runtime_error("Nome de time vazio ou duplicado.");
                }
            } else if (campos[0] == "PARTIDA") {
                if (campos.size() != 5) {
                    throw std::runtime_error("Registro PARTIDA deve ter cinco campos.");
                }
                iniciouPartidas = true;
                const int jogosA = lerInteiro(campos[3]);
                const int jogosB = lerInteiro(campos[4]);
                const ResultadoRegistro resultado = temporario.registrarPartida(
                    campos[1], campos[2], jogosA, jogosB);
                switch (resultado) {
                case SUCESSO: break;
                case TIME_NAO_CADASTRADO:
                    throw std::runtime_error("Partida com time nao cadastrado.");
                case MESMO_TIME:
                    throw std::runtime_error("Partida de um time contra ele mesmo.");
                case PLACAR_INVALIDO:
                    throw std::runtime_error("Placar de MD3 invalido.");
                case CONFRONTO_REPETIDO:
                    throw std::runtime_error("Confronto repetido.");
                }
            } else {
                throw std::runtime_error("Tipo de registro desconhecido.");
            }
        } catch (const std::runtime_error& erro) {
            throw std::runtime_error(caminho + ": linha "
                + std::to_string(numeroLinha) + ": " + erro.what());
        }
    }
    if (entrada.bad() || !entrada.eof()) {
        throw std::runtime_error("Falha durante a leitura: " + caminho);
    }
    // Remove apenas o estado de fim de arquivo antes de conferir o fechamento.
    entrada.clear();
    entrada.close();
    if (entrada.fail()) {
        throw std::runtime_error("Falha ao fechar a leitura: " + caminho);
    }
    campeonato = temporario;
    return true;
}

void ArquivoCampeonato::salvar(const Campeonato& campeonato) const {
    std::ofstream saida(caminho.c_str(), std::ios::out | std::ios::trunc);
    if (!saida.is_open()) {
        throw std::runtime_error("Nao foi possivel abrir para escrita: " + caminho);
    }
    const std::vector<Time> times = campeonato.listarTimes();
    for (std::vector<Time>::size_type i = 0; i < times.size(); ++i) {
        saida << "TIME;" << escapar(times[i].getNome()) << '\n';
    }
    const std::vector<Partida> partidas = campeonato.listarPartidas();
    for (std::vector<Partida>::size_type i = 0; i < partidas.size(); ++i) {
        saida << "PARTIDA;" << escapar(partidas[i].getChaveTimeA()) << ';'
              << escapar(partidas[i].getChaveTimeB()) << ';'
              << partidas[i].getJogosA() << ';' << partidas[i].getJogosB() << '\n';
    }
    saida.close();
    if (saida.fail()) {
        throw std::runtime_error("Falha ao escrever ou fechar o arquivo: " + caminho);
    }
}
