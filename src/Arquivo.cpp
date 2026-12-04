#include "Arquivo.hpp"

#include <cerrno>
#include <cstddef>
#include <fstream>
#include <list>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

/*
 * Formato de dados.txt (uma linha por registro, campos separados por ';'):
 *
 * L;codigoBarras;numeroChamada;titulo;autor;ano
 * U;cpf;nome
 * E;cpf;codigoBarras
 *
 * Campos de texto usam escape:
 *   \\  vira uma barra invertida
 *   \;  vira um ponto e virgula
 *   \n  vira uma quebra de linha
 *   \r  vira um retorno de carro
 *
 * A linha E representa um emprestimo ativo. O livro L nao guarda o CPF
 * do usuario; quem guarda essa informacao e a linha E.
 */

namespace {

std::string mensagemLinha(int numeroLinha, const std::string& motivo) {
    std::ostringstream texto;
    texto << "Linha " << numeroLinha << ": " << motivo;
    return texto.str();
}

// Prepara um campo de texto para ser gravado entre pontos e virgulas.
std::string escaparCampo(const std::string& texto) {
    std::string resultado;

    std::size_t i = 0;
    while (i < texto.size()) {
        char c = texto[i];

        if (c == '\\') {
            resultado += "\\\\";
        } else if (c == ';') {
            resultado += "\\;";
        } else if (c == '\n') {
            resultado += "\\n";
        } else if (c == '\r') {
            resultado += "\\r";
        } else {
            resultado += c;
        }

        ++i;
    }

    return resultado;
}

// Separa a linha nos pontos e virgulas que NAO estao escapados e, ao mesmo
// tempo, desfaz os escapes dos campos de texto.
std::vector<std::string> dividirCampos(const std::string& linha,
                                       int numeroLinha) {
    std::vector<std::string> campos;
    std::string campoAtual;
    bool dentroDeEscape = false;

    std::size_t i = 0;
    while (i < linha.size()) {
        char c = linha[i];

        if (dentroDeEscape) {
            if (c == '\\') {
                campoAtual += '\\';
            } else if (c == ';') {
                campoAtual += ';';
            } else if (c == 'n') {
                campoAtual += '\n';
            } else if (c == 'r') {
                campoAtual += '\r';
            } else {
                throw std::runtime_error(
                    mensagemLinha(numeroLinha, "escape invalido"));
            }
            dentroDeEscape = false;
        } else if (c == '\\') {
            dentroDeEscape = true;
        } else if (c == ';') {
            campos.push_back(campoAtual);
            campoAtual.clear();
        } else {
            campoAtual += c;
        }

        ++i;
    }

    if (dentroDeEscape) {
        throw std::runtime_error(
            mensagemLinha(numeroLinha, "barra invertida sem caractere depois"));
    }

    campos.push_back(campoAtual);
    return campos;
}

// Converte o campo ano para inteiro e recusa texto sobrando depois do numero.
int converterAno(const std::string& texto, int numeroLinha) {
    std::istringstream entrada(texto);
    int ano = 0;
    char sobra = '\0';

    if (!(entrada >> ano) || (entrada >> sobra)) {
        throw std::runtime_error(mensagemLinha(numeroLinha, "ano invalido"));
    }

    return ano;
}

} // namespace

Arquivo::Arquivo(const std::string& nomeArquivo)
    : nomeArquivo(nomeArquivo) {
}

void Arquivo::salvar(const Biblioteca& biblioteca) const {
    std::ofstream saida(nomeArquivo.c_str(), std::ios::out | std::ios::trunc);

    if (!saida.is_open()) {
        throw std::runtime_error(
            "Nao foi possivel abrir o arquivo para salvar: " + nomeArquivo);
    }

    // 1) Todos os livros.
    const std::map<std::string, Livro>& livros = biblioteca.getLivros();
    std::map<std::string, Livro>::const_iterator itLivro = livros.begin();
    while (itLivro != livros.end()) {
        const Livro& livro = itLivro->second;

        saida << "L;"
              << escaparCampo(livro.getCodigoBarras()) << ';'
              << escaparCampo(livro.getNumeroChamada()) << ';'
              << escaparCampo(livro.getTitulo()) << ';'
              << escaparCampo(livro.getAutor()) << ';'
              << livro.getAno() << '\n';

        ++itLivro;
    }

    // 2) Todos os usuarios.
    const std::map<std::string, Usuario>& usuarios = biblioteca.getUsuarios();
    std::map<std::string, Usuario>::const_iterator itUsuario = usuarios.begin();
    while (itUsuario != usuarios.end()) {
        const Usuario& usuario = itUsuario->second;

        saida << "U;"
              << escaparCampo(usuario.getCpf()) << ';'
              << escaparCampo(usuario.getNome()) << '\n';

        ++itUsuario;
    }

    // 3) Emprestimos ativos. Cada codigo na lista do usuario vira uma linha E.
    // A ordem da list e preservada.
    itUsuario = usuarios.begin();
    while (itUsuario != usuarios.end()) {
        const Usuario& usuario = itUsuario->second;
        const std::list<std::string>& emprestados = usuario.getEmprestados();

        std::list<std::string>::const_iterator itEmprestado =
            emprestados.begin();
        while (itEmprestado != emprestados.end()) {
            saida << "E;"
                  << escaparCampo(usuario.getCpf()) << ';'
                  << escaparCampo(*itEmprestado) << '\n';

            ++itEmprestado;
        }

        ++itUsuario;
    }

    if (!saida) {
        throw std::runtime_error("Erro ao escrever o arquivo: " + nomeArquivo);
    }

    saida.close();
    if (saida.fail()) {
        throw std::runtime_error("Erro ao fechar o arquivo: " + nomeArquivo);
    }
}

void Arquivo::carregar(Biblioteca& biblioteca) const {
    std::ifstream entrada;
    errno = 0;
    entrada.open(nomeArquivo.c_str());

    if (!entrada.is_open()) {
        // Arquivo ausente na primeira execucao nao e erro: a biblioteca
        // comeca vazia e o arquivo sera criado no primeiro salvar().
        if (errno == ENOENT) {
            return;
        }

        throw std::runtime_error(
            "Nao foi possivel abrir o arquivo para leitura: " + nomeArquivo);
    }

    std::vector<std::string> linhasDeEmprestimo;
    std::vector<int> numerosDasLinhasDeEmprestimo;

    std::string linha;
    int numeroLinha = 0;

    while (std::getline(entrada, linha)) {
        ++numeroLinha;

        // Remove o '\r' de um arquivo gravado no Windows e lido em outro
        // sistema, para que ele nao entre no ultimo campo.
        if (!linha.empty() && linha[linha.size() - 1] == '\r') {
            linha.erase(linha.size() - 1);
        }

        if (linha.empty()) {
            continue;
        }

        std::vector<std::string> campos = dividirCampos(linha, numeroLinha);
        const std::string& tipo = campos[0];

        if (tipo == "L") {
            if (campos.size() != 6) {
                throw std::runtime_error(mensagemLinha(
                    numeroLinha, "registro L com numero de campos invalido"));
            }

            int ano = converterAno(campos[5], numeroLinha);

            // Reaproveita as validacoes da Biblioteca: codigo, numero de
            // chamada, ano, duplicidade e coerencia da obra.
            std::string resposta = biblioteca.cadastrarLivro(
                campos[1], campos[2], campos[3], campos[4], ano);

            if (resposta != "Livro cadastrado com sucesso!") {
                throw std::runtime_error(mensagemLinha(numeroLinha, resposta));
            }
        } else if (tipo == "U") {
            if (campos.size() != 3) {
                throw std::runtime_error(mensagemLinha(
                    numeroLinha, "registro U com numero de campos invalido"));
            }

            std::string resposta =
                biblioteca.cadastrarUsuario(campos[1], campos[2]);

            if (resposta != "Usuario cadastrado com sucesso!") {
                throw std::runtime_error(mensagemLinha(numeroLinha, resposta));
            }
        } else if (tipo == "E") {
            if (campos.size() != 3) {
                throw std::runtime_error(mensagemLinha(
                    numeroLinha, "registro E com numero de campos invalido"));
            }

            // Guarda a linha e o numero para aplicar o emprestimo somente
            // depois de ler todos os L e U. Assim a ordem dos registros no
            // arquivo nao interfere na carga.
            linhasDeEmprestimo.push_back(linha);
            numerosDasLinhasDeEmprestimo.push_back(numeroLinha);
        } else {
            throw std::runtime_error(mensagemLinha(
                numeroLinha, "tipo de registro desconhecido"));
        }
    }

    if (entrada.bad()) {
        throw std::runtime_error("Erro ao ler o arquivo: " + nomeArquivo);
    }

    // Agora que livros e usuarios existem, aplica os emprestimos ativos.
    std::size_t i = 0;
    while (i < linhasDeEmprestimo.size()) {
        std::vector<std::string> campos = dividirCampos(
            linhasDeEmprestimo[i], numerosDasLinhasDeEmprestimo[i]);

        // emprestar() atualiza o livro e a lista do usuario e reaplica as
        // regras de limite, disponibilidade e obra repetida.
        std::string resposta = biblioteca.emprestar(campos[1], campos[2]);

        if (resposta.compare(0, 4, "OK: ") != 0) {
            throw std::runtime_error(mensagemLinha(
                numerosDasLinhasDeEmprestimo[i], resposta));
        }

        ++i;
    }
}
