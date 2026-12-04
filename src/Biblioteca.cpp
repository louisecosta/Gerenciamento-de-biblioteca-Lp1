#include "Biblioteca.hpp"

#include <algorithm>
#include <list>
#include <stdexcept>
#include <utility>
#include <vector>

static bool todosDigitos(const std::string& texto) {
    for (char c : texto) {
        if (c < '0' || c > '9') {
            return false;
        }
    }
    return true;
}

static bool vazioOuSoEspacos(const std::string& texto) {
    for (char c : texto) {
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r'
            && c != '\f' && c != '\v') {
            return false;
        }
    }
    return true;
}

std::string Biblioteca::cadastrarLivro(const std::string& codigoBarras,
                                       const std::string& numeroChamada,
                                       const std::string& titulo,
                                       const std::string& autor, int ano) {
    if (codigoBarras.size() != 10 || !todosDigitos(codigoBarras)) {
        throw std::invalid_argument("Codigo de barras invalido");
    }

    if (livros.find(codigoBarras) != livros.end()) {
        throw std::runtime_error("Cadastro ja existente");
    }

    if (numeroChamada.size() != 5 || !todosDigitos(numeroChamada)) {
        throw std::invalid_argument("Numero de chamada invalido");
    }

    if (ano < 1 || ano > 2026) {
        throw std::invalid_argument("Ano invalido");
    }

    if (vazioOuSoEspacos(titulo)) {
        throw std::invalid_argument("Titulo invalido");
    }

    if (vazioOuSoEspacos(autor)) {
        throw std::invalid_argument("Autor invalido");
    }

    std::map<std::string, Livro>::const_iterator it = livros.begin();
    while (it != livros.end()) {
        const Livro& existente = it->second;
        if (existente.getNumeroChamada() == numeroChamada
            && (existente.getTitulo() != titulo
                || existente.getAutor() != autor
                || existente.getAno() != ano)) {
            throw std::runtime_error("Dados inconsistentes");
        }
        ++it;
    }

    Livro novo(codigoBarras, numeroChamada, titulo, autor, ano);
    livros.insert(std::make_pair(codigoBarras, novo));
    return "Livro cadastrado com sucesso!";
}

static bool todosIguais(const std::string& texto) {
    for (char c : texto) {
        if (c != texto[0]) {
            return false;
        }
    }
    return true;
}

std::string Biblioteca::cadastrarUsuario(const std::string& cpf,
                                         const std::string& nome) {
    if (cpf.size() != 11 || !todosDigitos(cpf) || todosIguais(cpf)) {
        throw std::invalid_argument("CPF invalido");
    }

    if (vazioOuSoEspacos(nome)) {
        throw std::invalid_argument("Nome invalido");
    }

    if (usuarios.find(cpf) != usuarios.end()) {
        throw std::runtime_error("Cadastro ja existente");
    }

    Usuario novo(cpf, nome);
    usuarios.insert(std::make_pair(cpf, novo));
    return "Usuario cadastrado com sucesso!";
}

std::string Biblioteca::emprestar(const std::string& cpf,
                                  const std::string& codigoBarras) {
    std::map<std::string, Usuario>::iterator itUsuario = usuarios.find(cpf);
    if (itUsuario == usuarios.end()) {
        throw std::runtime_error("Usuario nao encontrado");
    }

    if (!itUsuario->second.podeEmprestar()) {
        throw std::runtime_error("Limite de empretimos atingido");
    }

    std::map<std::string, Livro>::iterator itLivro = livros.find(codigoBarras);
    if (itLivro == livros.end()) {
        throw std::runtime_error("Livro fora do acervo");
    }

    if (!itLivro->second.estaDisponivel()) {
        throw std::runtime_error("Livro indisponivel");
    }

    const std::list<std::string>& emprestados =
        itUsuario->second.getEmprestados();
    std::list<std::string>::const_iterator it = emprestados.begin();
    while (it != emprestados.end()) {
        std::map<std::string, Livro>::const_iterator itEmprestado =
            livros.find(*it);
        if (itEmprestado != livros.end()
            && itEmprestado->second.getNumeroChamada()
                   == itLivro->second.getNumeroChamada()) {
            throw std::runtime_error("Usuario ja possui este livro");
        }
        ++it;
    }

    itLivro->second.emprestarPara(cpf);
    itUsuario->second.adicionarEmprestimo(codigoBarras);

    return "OK: Emprestimo realizado. " + itLivro->second.getTitulo()
           + " agora esta com " + itUsuario->second.getNome() + ".";
}

std::string Biblioteca::devolver(const std::string& codigoBarras) {
    std::map<std::string, Livro>::iterator itLivro = livros.find(codigoBarras);
    if (itLivro == livros.end()) {
        throw std::runtime_error("Devolucao invalida");
    }

    if (itLivro->second.estaDisponivel()) {
        throw std::runtime_error("Devolucao invalida");
    }

    std::map<std::string, Usuario>::iterator itUsuario =
        usuarios.find(itLivro->second.getCpfMutuario());
    if (itUsuario == usuarios.end()) {
        throw std::runtime_error("Dados inconsistentes");
    }

    // O livro aponta para um usuario que deve ter este codigo na lista.
    const std::list<std::string>& emprestados =
        itUsuario->second.getEmprestados();
    if (std::find(emprestados.begin(), emprestados.end(), codigoBarras)
        == emprestados.end()) {
        throw std::runtime_error("Dados inconsistentes");
    }

    itUsuario->second.removerEmprestimo(codigoBarras);

    itLivro->second.devolver();
    return "Livro devolvido com sucesso!";
}

std::vector<Livro> Biblioteca::livrosDisponiveis() const {
    std::vector<Livro> disponiveis;
    std::map<std::string, Livro>::const_iterator it = livros.begin();
    while (it != livros.end()) {
        if (it->second.estaDisponivel()) {
            disponiveis.push_back(it->second);
        }
        ++it;
    }
    std::sort(disponiveis.begin(), disponiveis.end());
    return disponiveis;
}

const Livro* Biblioteca::buscarLivro(const std::string& codigoBarras) const {
    std::map<std::string, Livro>::const_iterator it = livros.find(codigoBarras);
    if (it == livros.end()) {
        return nullptr;
    }
    return &it->second;
}

const Usuario* Biblioteca::buscarUsuario(const std::string& cpf) const {
    std::map<std::string, Usuario>::const_iterator it = usuarios.find(cpf);
    if (it == usuarios.end()) {
        return nullptr;
    }
    return &it->second;
}

const std::map<std::string, Livro>& Biblioteca::getLivros() const {
    return livros;
}

const std::map<std::string, Usuario>& Biblioteca::getUsuarios() const {
    return usuarios;
}
