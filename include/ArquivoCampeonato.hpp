#ifndef ARQUIVO_CAMPEONATO_HPP
#define ARQUIVO_CAMPEONATO_HPP

#include <string>
#include <cstdint>
#include <vector>

#include "Campeonato.hpp"

class ArquivoCampeonato {
private:
    // Estado interno de uma copia; os objetos continuam guardados por valor.
    struct Copia {
        bool existe;
        bool inacessivel;
        bool valida;
        std::uint64_t geracao;
        std::string dados;
        std::string erro;
        Campeonato campeonato;

        Copia();
    };

    std::string caminho;

    static std::string escapar(const std::string& texto);
    static bool separarCampos(const std::string& linha,
                              std::vector<std::string>& campos, std::string& erro);
    static bool lerInteiro(const std::string& texto, int& numero);
    static bool lerNatural(const std::string& texto, std::uint64_t& numero);
    static std::uint64_t somaVerificacao(const std::string& dados);
    // Retorna 0 para ausente, 1 para lido e -1 para falha de acesso/leitura.
    static int lerArquivo(const std::string& nome, std::string& dados,
                          std::string& erro);
    static void escreverArquivo(const std::string& nome, const std::string& dados);
    static bool interpretarDados(const std::string& dados, const std::string& nome,
                                  Campeonato& destino, std::string& erro);
    static std::string serializar(const Campeonato& campeonato);
    Copia lerVersao(int indice) const;
    Copia lerLegado() const;
    // -1: nenhuma valida; -2: empate de geracao com conteudos diferentes.
    static int escolherVersao(const Copia& zero, const Copia& um);

public:
    explicit ArquivoCampeonato(const std::string& caminho);

    // Escolhe a maior geracao valida; usa o arquivo antigo como fallback.
    // Retorna false e deixa vazio somente se todos os arquivos estiverem ausentes.
    // Registros invalidos/falhas sem recuperacao lancam std::runtime_error.
    bool carregar(Campeonato& campeonato) const;

    // Alterna .v0/.v1 e grava .ok por ultimo, preservando a copia ativa e o legado.
    // Falhas de acesso, escrita, fechamento ou controle lancam std::runtime_error.
    void salvar(const Campeonato& campeonato) const;
};

#endif
