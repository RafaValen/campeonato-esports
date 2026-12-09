#ifndef ARQUIVO_CAMPEONATO_HPP
#define ARQUIVO_CAMPEONATO_HPP

#include <string>
#include <vector>

#include "Campeonato.hpp"

class ArquivoCampeonato {
private:
    std::string caminho;

    static std::string escapar(const std::string& texto);
    static std::vector<std::string> separarCampos(const std::string& linha);
    static int lerInteiro(const std::string& texto);

public:
    explicit ArquivoCampeonato(const std::string& caminho);

    // Retorna false e deixa o campeonato vazio se o arquivo nao existir.
    // Em caso de sucesso, substitui os dados e retorna true.
    // Falhas lancam std::runtime_error sem alterar o campeonato recebido.
    bool carregar(Campeonato& campeonato) const;

    // Sobrescreve o arquivo com o estado completo do campeonato.
    // Falhas de abertura, escrita ou fechamento lancam std::runtime_error.
    void salvar(const Campeonato& campeonato) const;
};

#endif
