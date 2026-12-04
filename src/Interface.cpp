#include "Interface.hpp"
#include "Arquivo.hpp"

#include <cstddef>
#include <exception>
#include <iostream>
#include <limits>
#include <list>
#include <stdexcept>
#include <string>
#include <vector>

static bool perguntarMaisAcao() {
    std::string resposta;
    while (true) {
        std::cout << "Fazer mais alguma acao? (s/n)" << std::endl;
        if (!(std::cin >> resposta)) {
            return false;
        }
        if (resposta == "s") {
            return true;
        }
        if (resposta == "n") {
            return false;
        }
    }
}

static void opcaoCadastrarLivro(Biblioteca& biblioteca) {
    std::string codigoBarras;
    std::string numeroChamada;
    std::string titulo;
    std::string autor;
    int ano = 0;

    std::cout << "Codigo de barras: ";
    std::cin >> codigoBarras;

    std::cout << "Numero de chamada: ";
    std::cin >> numeroChamada;

    std::cout << "Titulo: ";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::getline(std::cin, titulo);

    std::cout << "Autor: ";
    std::getline(std::cin, autor);

    std::cout << "Ano: ";
    try {
        std::string textoAno;
        std::getline(std::cin, textoAno);

        std::size_t pos = 0;
        ano = std::stoi(textoAno, &pos);

        // Rejeita entradas como "2020abc": stoi para no 'a' e pos fica
        // menor que o tamanho do texto.
        if (pos != textoAno.size()) {
            throw std::invalid_argument("Ano invalido");
        }
    } catch (const std::exception& e) {
        // Qualquer falha do stoi usa a mesma mensagem amigavel.
        (void)e;
        std::cout << "Ano invalido" << std::endl;
        return;
    }

    try {
        std::cout << biblioteca.cadastrarLivro(codigoBarras, numeroChamada,
                                               titulo, autor, ano)
                  << std::endl;
    } catch (const std::exception& e) {
        std::cout << e.what() << std::endl;
    }
}

static void opcaoCadastrarUsuario(Biblioteca& biblioteca) {
    std::string cpf;
    std::string nome;

    std::cout << "CPF: ";
    std::cin >> cpf;

    std::cout << "Nome: ";
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    std::getline(std::cin, nome);

    try {
        std::cout << biblioteca.cadastrarUsuario(cpf, nome) << std::endl;
    } catch (const std::exception& e) {
        std::cout << e.what() << std::endl;
    }
}

static void opcaoRegistrarEmprestimo(Biblioteca& biblioteca) {
    std::string cpf;
    std::string codigoBarras;

    std::cout << "Digite o CPF do usuario: ";
    std::cin >> cpf;

    std::cout << "Codigo de barras do livro: ";
    std::cin >> codigoBarras;

    try {
        std::cout << biblioteca.emprestar(cpf, codigoBarras) << std::endl;
    } catch (const std::exception& e) {
        std::cout << e.what() << std::endl;
    }
}

static void opcaoRegistrarDevolucao(Biblioteca& biblioteca) {
    std::string codigoBarras;

    std::cout << "Codigo de barras do livro: ";
    std::cin >> codigoBarras;

    try {
        std::cout << biblioteca.devolver(codigoBarras) << std::endl;
    } catch (const std::exception& e) {
        std::cout << e.what() << std::endl;
    }
}

static void opcaoListarLivros(Biblioteca& biblioteca) {
    std::vector<Livro> disponiveis = biblioteca.livrosDisponiveis();

    if (disponiveis.empty()) {
        std::cout << "Nenhum livro disponivel" << std::endl;
        return;
    }

    std::vector<Livro>::const_iterator it = disponiveis.begin();
    while (it != disponiveis.end()) {
        std::cout << it->getTitulo() << " - " << it->getAutor() << " - "
                  << it->getCodigoBarras() << std::endl;
        ++it;
    }
}

static void opcaoConsultarUsuario(Biblioteca& biblioteca) {
    std::string cpf;

    std::cout << "CPF: ";
    std::cin >> cpf;

    const Usuario* usuario = biblioteca.buscarUsuario(cpf);
    if (usuario == nullptr) {
        std::cout << "Usuario nao encontrado" << std::endl;
        return;
    }

    std::cout << "CPF: " << usuario->getCpf() << std::endl;
    std::cout << "Nome: " << usuario->getNome() << std::endl;
    std::cout << "Livros emprestados:" << std::endl;

    const std::list<std::string>& emprestados = usuario->getEmprestados();
    if (emprestados.empty()) {
        std::cout << "Nenhum livro emprestado" << std::endl;
        return;
    }

    std::list<std::string>::const_iterator it = emprestados.begin();
    while (it != emprestados.end()) {
        const Livro* livro = biblioteca.buscarLivro(*it);
        if (livro != nullptr) {
            std::cout << livro->getTitulo() << " (" << *it << ")" << std::endl;
        } else {
            std::cout << *it << std::endl;
        }
        ++it;
    }
}

static void menu(Biblioteca& biblioteca) {
    while (true) {
        std::cout << "1 - Cadastrar livro" << std::endl;
        std::cout << "2 - Cadastrar usuario" << std::endl;
        std::cout << "3 - Registrar emprestimo" << std::endl;
        std::cout << "4 - Registrar devolucao" << std::endl;
        std::cout << "5 - Listar livros disponiveis" << std::endl;
        std::cout << "6 - Consultar usuario" << std::endl;
        std::cout << "0 - Sair" << std::endl;
        std::cout << "Escolha uma opcao: ";

        int opcao = 0;
        if (!(std::cin >> opcao)) {
            if (std::cin.eof()) {
                return;
            }
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Opcao invalida" << std::endl;
            continue;
        }

        if (opcao == 0) {
            return;
        }

        if (opcao == 1) {
            opcaoCadastrarLivro(biblioteca);
            if (!perguntarMaisAcao()) {
                return;
            }
        } else if (opcao == 2) {
            opcaoCadastrarUsuario(biblioteca);
            if (!perguntarMaisAcao()) {
                return;
            }
        } else if (opcao == 3) {
            opcaoRegistrarEmprestimo(biblioteca);
            if (!perguntarMaisAcao()) {
                return;
            }
        } else if (opcao == 4) {
            opcaoRegistrarDevolucao(biblioteca);
            if (!perguntarMaisAcao()) {
                return;
            }
        } else if (opcao == 5) {
            opcaoListarLivros(biblioteca);
            if (!perguntarMaisAcao()) {
                return;
            }
        } else if (opcao == 6) {
            opcaoConsultarUsuario(biblioteca);
            if (!perguntarMaisAcao()) {
                return;
            }
        } else {
            std::cout << "Opcao invalida" << std::endl;
        }
    }
}

void executar(Biblioteca& biblioteca) {
    Arquivo arquivo; // usa dados.txt

    // Erro ao carregar impede abrir o menu, para nao salvar por cima do
    // arquivo original com uma biblioteca incompleta.
    try {
        arquivo.carregar(biblioteca);
    } catch (const std::exception& e) {
        std::cout << "Erro ao carregar: " << e.what() << std::endl;
        return;
    }

    menu(biblioteca);

    try {
        arquivo.salvar(biblioteca);
    } catch (const std::exception& e) {
        std::cout << "Erro ao salvar: " << e.what() << std::endl;
    }
}
