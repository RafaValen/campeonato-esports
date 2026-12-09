#include "ArquivoCampeonato.hpp"

#include <cerrno>
#include <cstdio>
#include <fstream>
#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>

ArquivoCampeonato::Copia::Copia()
    : existe(false), inacessivel(false), valida(false), geracao(0) {
}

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

bool ArquivoCampeonato::separarCampos(const std::string& linha,
                                     std::vector<std::string>& campos,
                                     std::string& erro) {
    campos.clear();
    std::string campo;
    for (std::string::size_type i = 0; i < linha.size(); ++i) {
        if (linha[i] == ';') {
            campos.push_back(campo);
            campo.clear();
        } else if (linha[i] == '\\') {
            ++i;
            if (i == linha.size()) {
                erro = "Escape incompleto.";
                return false;
            }
            switch (linha[i]) {
            case '\\': campo += '\\'; break;
            case ';': campo += ';'; break;
            case 'n': campo += '\n'; break;
            case 'r': campo += '\r'; break;
            default:
                erro = "Escape desconhecido.";
                return false;
            }
        } else {
            campo += linha[i];
        }
    }
    campos.push_back(campo);
    return true;
}

bool ArquivoCampeonato::lerInteiro(const std::string& texto, int& numero) {
    std::istringstream entrada(texto);
    entrada.imbue(std::locale::classic());
    char sobra;
    return (entrada >> numero) && !(entrada >> sobra);
}

bool ArquivoCampeonato::lerNatural(const std::string& texto, std::uint64_t& numero) {
    if (texto.empty()) {
        return false;
    }
    numero = 0;
    const std::uint64_t limite = std::numeric_limits<std::uint64_t>::max();
    for (std::string::size_type i = 0; i < texto.size(); ++i) {
        if (texto[i] < '0' || texto[i] > '9') {
            return false;
        }
        const unsigned int digito = static_cast<unsigned int>(texto[i] - '0');
        if (numero > (limite - digito) / 10) {
            return false;
        }
        numero = numero * 10 + digito;
    }
    return true;
}

std::uint64_t ArquivoCampeonato::somaVerificacao(const std::string& dados) {
    // FNV-1a de 64 bits. O transbordamento de inteiro sem sinal e definido.
    std::uint64_t soma = 14695981039346656037ULL;
    for (std::string::size_type i = 0; i < dados.size(); ++i) {
        soma ^= static_cast<unsigned char>(dados[i]);
        soma *= 1099511628211ULL;
    }
    return soma;
}

int ArquivoCampeonato::lerArquivo(const std::string& nome, std::string& dados,
                                 std::string& erro) {
    dados.clear();
    errno = 0;
    std::ifstream entrada(nome.c_str(), std::ios::in | std::ios::binary);
    if (!entrada.is_open()) {
        if (errno == ENOENT) {
            return 0;
        }
        erro = "Nao foi possivel abrir para leitura: " + nome;
        return -1;
    }
    char bloco[4096];
    while (entrada.read(bloco, sizeof bloco) || entrada.gcount() > 0) {
        dados.append(bloco, static_cast<std::string::size_type>(entrada.gcount()));
    }
    if (entrada.bad() || !entrada.eof()) {
        erro = "Falha durante a leitura: " + nome;
        return -1;
    }
    entrada.clear();
    entrada.close();
    if (entrada.fail()) {
        erro = "Falha ao fechar a leitura: " + nome;
        return -1;
    }
    return 1;
}

void ArquivoCampeonato::escreverArquivo(const std::string& nome,
                                       const std::string& dados) {
    std::ofstream saida(nome.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
    if (!saida.is_open()) {
        throw std::runtime_error("Nao foi possivel abrir para escrita: " + nome);
    }
    saida << dados;
    saida.close();
    if (saida.fail()) {
        throw std::runtime_error("Falha ao escrever ou fechar o arquivo: " + nome);
    }
}

bool ArquivoCampeonato::interpretarDados(const std::string& dados,
                                        const std::string& nome,
                                        Campeonato& destino, std::string& erro) {
    Campeonato temporario;
    std::istringstream entrada(dados);
    std::string linha;
    unsigned long numeroLinha = 0;
    bool iniciouPartidas = false;
    while (std::getline(entrada, linha)) {
        ++numeroLinha;
        if (!linha.empty() && linha[linha.size() - 1] == '\r') {
            linha.erase(linha.size() - 1);
        }
        const std::string contexto = nome + ": linha "
            + std::to_string(numeroLinha) + ": ";
        std::vector<std::string> campos;
        std::string motivo;
        if (!separarCampos(linha, campos, motivo)) {
            erro = contexto + motivo;
            return false;
        }
        if (campos[0] == "TIME") {
            if (campos.size() != 2 || iniciouPartidas) {
                erro = contexto + "Registro TIME invalido ou fora de ordem.";
                return false;
            }
            motivo = temporario.erroCadastroTime(campos[1]);
            if (!motivo.empty()) {
                erro = contexto + motivo;
                return false;
            }
            temporario.cadastrarTime(campos[1]);
        } else if (campos[0] == "PARTIDA") {
            if (campos.size() != 5) {
                erro = contexto + "Registro PARTIDA deve ter cinco campos.";
                return false;
            }
            iniciouPartidas = true;
            int jogosA;
            int jogosB;
            if (!lerInteiro(campos[3], jogosA) || !lerInteiro(campos[4], jogosB)) {
                erro = contexto + "Placar deve conter somente um inteiro valido.";
                return false;
            }
            motivo = temporario.erroRegistroPartida(campos[1], campos[2], jogosA, jogosB);
            if (!motivo.empty()) {
                erro = contexto + motivo;
                return false;
            }
            temporario.registrarPartida(campos[1], campos[2], jogosA, jogosB);
        } else {
            erro = contexto + "Tipo de registro desconhecido.";
            return false;
        }
    }
    if (entrada.bad() || !entrada.eof()) {
        erro = nome + ": falha ao interpretar os registros.";
        return false;
    }
    destino = temporario;
    return true;
}

std::string ArquivoCampeonato::serializar(const Campeonato& campeonato) {
    std::ostringstream saida;
    saida.imbue(std::locale::classic());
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
    if (!saida) {
        throw std::runtime_error("Falha ao preparar os registros para salvamento.");
    }
    return saida.str();
}

ArquivoCampeonato::Copia ArquivoCampeonato::lerVersao(int indice) const {
    Copia copia;
    const std::string nome = caminho + ".v" + std::to_string(indice);
    std::string confirmacao;
    std::string erroDados;
    std::string erroConfirmacao;
    const int dadosLidos = lerArquivo(nome, copia.dados, erroDados);
    const int confirmacaoLida = lerArquivo(nome + ".ok", confirmacao, erroConfirmacao);
    copia.existe = dadosLidos != 0 || confirmacaoLida != 0;
    copia.inacessivel = dadosLidos < 0 || confirmacaoLida < 0;
    if (copia.inacessivel) {
        copia.erro = erroDados + " " + erroConfirmacao;
        return copia;
    }
    if (!copia.existe) {
        return copia;
    }
    const std::string contexto = nome + ".ok: linha 1: ";
    if (dadosLidos != 1 || confirmacaoLida != 1) {
        copia.erro = contexto + "Dados ou confirmacao ausentes.";
        return copia;
    }
    // Exige o terminador completo e exatamente uma linha de controle.
    if (confirmacao.empty() || confirmacao[confirmacao.size() - 1] != '\n'
        || confirmacao.find('\n') != confirmacao.size() - 1) {
        copia.erro = contexto + "Confirmacao incompleta ou com linhas extras.";
        return copia;
    }
    confirmacao.erase(confirmacao.size() - 1);
    std::vector<std::string> campos;
    std::string motivo;
    std::uint64_t valores[5] = {0, 0, 0, 0, 0};
    if (!separarCampos(confirmacao, campos, motivo) || campos.size() != 7
        || campos[0] != "VERSAO" || campos[6] != "FIM") {
        copia.erro = contexto + "Formato de confirmacao invalido.";
        return copia;
    }
    for (int i = 0; i < 5; ++i) {
        if (!lerNatural(campos[i + 1], valores[i])) {
            copia.erro = contexto + "Campo numerico invalido ou fora do alcance.";
            return copia;
        }
    }
    copia.geracao = valores[0];
    if (copia.geracao == 0 || valores[1] != copia.dados.size()
        || valores[4] != somaVerificacao(copia.dados)) {
        copia.erro = contexto + "Geracao, tamanho ou soma de verificacao invalidos.";
        return copia;
    }
    if (!interpretarDados(copia.dados, nome, copia.campeonato, copia.erro)) {
        return copia;
    }
    if (valores[2] != copia.campeonato.listarTimes().size()
        || valores[3] != copia.campeonato.listarPartidas().size()) {
        copia.erro = contexto + "Quantidade de registros diferente da confirmacao.";
        return copia;
    }
    copia.valida = true;
    return copia;
}

ArquivoCampeonato::Copia ArquivoCampeonato::lerLegado() const {
    Copia copia;
    const int estado = lerArquivo(caminho, copia.dados, copia.erro);
    copia.existe = estado != 0;
    copia.inacessivel = estado < 0;
    if (estado == 1) {
        copia.valida = interpretarDados(copia.dados, caminho, copia.campeonato, copia.erro);
    }
    return copia;
}

int ArquivoCampeonato::escolherVersao(const Copia& zero, const Copia& um) {
    if (zero.valida && um.valida) {
        if (zero.geracao == um.geracao && zero.dados != um.dados) {
            return -2;
        }
        return zero.geracao >= um.geracao ? 0 : 1;
    }
    if (zero.valida) {
        return 0;
    }
    return um.valida ? 1 : -1;
}

bool ArquivoCampeonato::carregar(Campeonato& campeonato) const {
    Copia zero = lerVersao(0);
    Copia um = lerVersao(1);
    const int ativa = escolherVersao(zero, um);
    if (ativa == -2) {
        throw std::runtime_error(caminho + ": geracoes iguais com conteudos diferentes.");
    }
    if (ativa >= 0) {
        campeonato = ativa == 0 ? zero.campeonato : um.campeonato;
        return true;
    }
    const Copia legado = lerLegado();
    if (legado.valida) {
        campeonato = legado.campeonato;
        return true;
    }
    if (!zero.existe && !um.existe && !legado.existe) {
        campeonato = Campeonato();
        return false;
    }
    throw std::runtime_error(caminho + ": nenhuma copia recuperavel. "
        + zero.erro + " " + um.erro + " " + legado.erro);
}

void ArquivoCampeonato::salvar(const Campeonato& campeonato) const {
    const Copia zero = lerVersao(0);
    const Copia um = lerVersao(1);
    const int ativa = escolherVersao(zero, um);
    if (zero.inacessivel || um.inacessivel || ativa == -2) {
        throw std::runtime_error(caminho + ": nao e seguro escolher a copia a reutilizar. "
            + zero.erro + " " + um.erro);
    }
    if (ativa < 0) {
        const Copia legado = lerLegado();
        if (!legado.valida && (zero.existe || um.existe || legado.existe)) {
            throw std::runtime_error(caminho + ": nenhuma copia recuperavel para preservar. "
                + zero.erro + " " + um.erro + " " + legado.erro);
        }
    }
    const std::uint64_t anterior = ativa == 0 ? zero.geracao :
        (ativa == 1 ? um.geracao : 0);
    if (anterior == std::numeric_limits<std::uint64_t>::max()) {
        throw std::runtime_error(caminho + ": limite do contador de geracoes atingido.");
    }
    const int destino = ativa == 0 ? 1 : 0;
    const std::string nome = caminho + ".v" + std::to_string(destino);
    // Prepara tudo antes de invalidar ou modificar a copia inativa.
    const std::string dados = serializar(campeonato);
    std::ostringstream controle;
    controle.imbue(std::locale::classic());
    controle << "VERSAO;" << anterior + 1 << ';' << dados.size() << ';'
             << campeonato.listarTimes().size() << ';'
             << campeonato.listarPartidas().size() << ';'
             << somaVerificacao(dados) << ";FIM\n";
    if (!controle) {
        throw std::runtime_error(nome + ".ok: falha ao preparar confirmacao.");
    }
    const std::string confirmacao = controle.str();
    errno = 0;
    if (std::remove((nome + ".ok").c_str()) != 0 && errno != ENOENT) {
        throw std::runtime_error(nome + ".ok: nao foi possivel invalidar confirmacao antiga.");
    }
    escreverArquivo(nome, dados);
    // So publica a confirmacao depois que escreverArquivo conferiu o fechamento.
    escreverArquivo(nome + ".ok", confirmacao);
}
