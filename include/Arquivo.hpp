#ifndef ARQUIVO_HPP
#define ARQUIVO_HPP

#include <string>

#include "Biblioteca.hpp"

// Classe responsavel por toda a leitura e escrita do arquivo de dados.
// As classes do sistema continuam sem abrir arquivo e sem usar cin/cout.
class Arquivo {
public:
    explicit Arquivo(const std::string& nomeArquivo = "dados.txt");

    // Grava a biblioteca inteira. Nao altera a biblioteca.
    void salvar(const Biblioteca& biblioteca) const;

    // Le o arquivo e preenche uma biblioteca vazia.
    // Se o arquivo nao existir, a biblioteca continua vazia.
    void carregar(Biblioteca& biblioteca) const;

private:
    std::string nomeArquivo;
};

#endif
