#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Definição da constante para o nome do arquivo binário
#define NOME_ARQUIVO "dados_biblioteca.bin"
#define NOME_RELATORIO "relatorio_biblioteca.txt"
#define MAX_TITULO 100
#define MAX_AUTOR 100

// 1. Estrutura de Dados (struct)
typedef struct {
    int id_registro;
    char titulo[MAX_TITULO];
    char autor[MAX_AUTOR];
    float preco;
    int ativo; // Novo campo: 1 para ativo, 0 para "excluído" (exclusão lógica)
} Livro;

// Protótipos das Funções (Modularização)
void limpaBuffer(void);
void ler_string_segura(char *str, int max_size);
long tamanho(FILE *arquivo);
void cadastrar(FILE *arquivo, long *num_registros);
void consultar(FILE *arquivo);
// 📌 NOVA FUNÇÃO: Excluir item
void excluir(FILE *arquivo, long *num_registros);
// 📌 NOVA FUNÇÃO: Gerar relatório
void gerar_relatorio(FILE *arquivo);
void menu(FILE *arquivo);

// ------------------------------------------------
// Funções Auxiliares
void limpaBuffer(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

void ler_string_segura(char *str, int max_size) {
    if (fgets(str, max_size, stdin) != NULL) {
        str[strcspn(str, "\n")] = 0;
    }
}

// ------------------------------------------------
// 2. Requisito Mínimo: tamanho()
// Calcula e retorna o número total de registros NO ARQUIVO (incluindo os excluídos logicamente).
long tamanho(FILE *arquivo) {
    if (arquivo == NULL) {
        printf("Erro: Arquivo não está aberto para calcular o tamanho.\n");
        return 0;
    }
    
    // Move o ponteiro para o final do arquivo (SEEK_END)
    fseek(arquivo, 0, SEEK_END);
    
    // ftell retorna a posição atual (tamanho total em bytes)
    long tamanho_em_bytes = ftell(arquivo);
    
    // Retorna para o início do arquivo para operações subsequentes
    rewind(arquivo); 
    
    // Retorna o número de registros (tamanho em bytes / tamanho da struct)
    return tamanho_em_bytes / sizeof(Livro);
}

// ------------------------------------------------
// 3. Requisito Mínimo: cadastrar()
void cadastrar(FILE *arquivo, long *num_registros) {
    Livro novoLivro;
    
    // O ID é o número total de registros (físicos) + 1
    novoLivro.id_registro = *num_registros + 1;
    novoLivro.ativo = 1; // Marca como ATIVO

    printf("\n--- Cadastrar Novo Livro ---\n");
    printf("ID do Registro: %d\n", novoLivro.id_registro);

    printf("Título: ");
    ler_string_segura(novoLivro.titulo, MAX_TITULO);

    printf("Autor: ");
    ler_string_segura(novoLivro.autor, MAX_AUTOR);

    printf("Preço (R$): ");
    if (scanf("%f", &novoLivro.preco) != 1) {
        printf("Entrada inválida. Cadastro cancelado.\n");
        limpaBuffer();
        return;
    }
    limpaBuffer();

    // Posiciona o ponteiro no final do arquivo (fseek(SEEK_END))
    fseek(arquivo, 0, SEEK_END);

    // Salva a struct no final do arquivo (fwrite)
    if (fwrite(&novoLivro, sizeof(Livro), 1, arquivo) == 1) {
        printf("\n✅ Livro \"%s\" (ID: %d) cadastrado com sucesso!\n", novoLivro.titulo, novoLivro.id_registro);
        // Atualiza o contador de registros FÍSICOS
        (*num_registros)++;
    } else {
        printf("\n❌ Erro ao salvar o registro no arquivo.\n");
    }
}

// ------------------------------------------------
// 4. Requisito Mínimo: consultar()
void consultar(FILE *arquivo) {
    int id_busca;
    long num_registros = tamanho(arquivo);

    if (num_registros == 0) {
        printf("\nO arquivo está vazio. Não há livros para consultar.\n");
        return;
    }

    printf("\n--- Consultar Livro por ID ---\n");
    printf("Total de registros no arquivo: %ld\n", num_registros);
    printf("Digite o ID do registro (1 a %ld): ", num_registros);
    
    if (scanf("%d", &id_busca) != 1) {
        printf("Entrada inválida. Consulta cancelada.\n");
        limpaBuffer();
        return;
    }
    limpaBuffer();

    if (id_busca < 1 || id_busca > num_registros) {
        printf("\n❌ ID inválido. Por favor, digite um ID entre 1 e %ld.\n", num_registros);
        return;
    }

    long offset = (long)(id_busca - 1) * sizeof(Livro);
    fseek(arquivo, offset, SEEK_SET);

    Livro livroConsultado;

    if (fread(&livroConsultado, sizeof(Livro), 1, arquivo) == 1) {
        if (livroConsultado.ativo == 0) {
             printf("\n--- Detalhes do Livro ID %d ---\n", livroConsultado.id_registro);
             printf("Registro Inativo/Excluído. Não é possível exibir detalhes.\n");
        } else {
            printf("\n--- Detalhes do Livro ID %d ---\n", livroConsultado.id_registro);
            printf("Título: %s\n", livroConsultado.titulo);
            printf("Autor: %s\n", livroConsultado.autor);
            printf("Preço: R$ %.2f\n", livroConsultado.preco);
        }
    } else {
        printf("\n❌ Erro de leitura ao tentar acessar o registro %d.\n", id_busca);
    }
}

// ------------------------------------------------
// 5. NOVO REQUISITO: excluir()
// Implementa a exclusão lógica, mudando o campo 'ativo' para 0.
void excluir(FILE *arquivo, long *num_registros) {
    int id_excluir;
    long total_registros = tamanho(arquivo);

    if (total_registros == 0) {
        printf("\nO arquivo está vazio. Não há livros para excluir.\n");
        return;
    }

    printf("\n--- Excluir Livro por ID ---\n");
    printf("Digite o ID do registro a ser excluído (1 a %ld): ", total_registros);
    
    if (scanf("%d", &id_excluir) != 1) {
        printf("Entrada inválida. Exclusão cancelada.\n");
        limpaBuffer();
        return;
    }
    limpaBuffer();

    if (id_excluir < 1 || id_excluir > total_registros) {
        printf("\n❌ ID inválido. Por favor, digite um ID entre 1 e %ld.\n", total_registros);
        return;
    }

    // 1. Calcular o deslocamento (offset)
    long offset = (long)(id_excluir - 1) * sizeof(Livro);

    // 2. Posicionar o ponteiro
    fseek(arquivo, offset, SEEK_SET);

    Livro livroParaExcluir;

    // 3. Ler o registro
    if (fread(&livroParaExcluir, sizeof(Livro), 1, arquivo) != 1) {
        printf("\n❌ Erro de leitura ao tentar acessar o registro %d.\n", id_excluir);
        return;
    }

    if (livroParaExcluir.ativo == 0) {
        printf("\n⚠️ O livro \"%s\" (ID: %d) já está inativo/excluído.\n", livroParaExcluir.titulo, livroParaExcluir.id_registro);
        return;
    }
    
    // 4. Modificar o campo (Exclusão Lógica)
    livroParaExcluir.ativo = 0;
    
    // 5. Posicionar o ponteiro novamente (voltar uma posição)
    fseek(arquivo, offset, SEEK_SET);

    // 6. Sobrescrever o registro modificado (fwrite)
    if (fwrite(&livroParaExcluir, sizeof(Livro), 1, arquivo) == 1) {
        printf("\n🗑️ Livro \"%s\" (ID: %d) excluído (logicamente) com sucesso!\n", livroParaExcluir.titulo, livroParaExcluir.id_registro);
        // Não alteramos *num_registros pois o registro continua no arquivo.
    } else {
        printf("\n❌ Erro ao sobrescrever o registro no arquivo.\n");
    }
}

// ------------------------------------------------
// 6. NOVO REQUISITO: gerar_relatorio()
// Gera um arquivo .txt com todos os registros ATIVOS.
void gerar_relatorio(FILE *arquivo) {
    FILE *relatorio;
    Livro livro;
    long num_registros = tamanho(arquivo);
    int count = 0;

    if (num_registros == 0) {
        printf("\nO arquivo binário está vazio. Relatório não gerado.\n");
        return;
    }

    // 1. Abrir o arquivo de relatório (w) para escrita de texto (cria ou sobrescreve)
    relatorio = fopen(NOME_RELATORIO, "w");
    if (relatorio == NULL) {
        fprintf(stderr, "\n❌ Erro: Não foi possível criar o arquivo de relatório: %s\n", NOME_RELATORIO);
        return;
    }

    fprintf(relatorio, "--- RELATÓRIO DA BIBLIOTECA (%ld REGISTROS FÍSICOS) ---\n", num_registros);
    fprintf(relatorio, "------------------------------------------------------------------------\n");
    
    // 2. Posicionar no início do arquivo binário
    rewind(arquivo);

    // 3. Percorrer o arquivo binário, lendo registro por registro
    while (fread(&livro, sizeof(Livro), 1, arquivo) == 1) {
        // 4. Escrever no arquivo .txt apenas os registros ATIVOS
        if (livro.ativo == 1) {
            fprintf(relatorio, "ID: %d | TÍTULO: %s\n", livro.id_registro, livro.titulo);
            fprintf(relatorio, "  Autor: %s | Preço: R$ %.2f\n", livro.autor, livro.preco);
            fprintf(relatorio, "------------------------------------------------------------------------\n");
            count++;
        }
    }

    // 5. Fechar o arquivo .txt
    fclose(relatorio);
    printf("\n📄 Relatório gerado com sucesso! Salvo em \"%s\".\n", NOME_RELATORIO);
    printf("Total de %d livros ativos no relatório.\n", count);
}

// ------------------------------------------------
// Função para exibir o menu e gerenciar as chamadas (ATUALIZADA)
void menu(FILE *arquivo) {
    int opcao;
    // O contador deve ser inicializado com o tamanho do arquivo
    long num_registros = tamanho(arquivo); 

    do {
        printf("\n============================================\n");
        printf("  GERENCIADOR DE BIBLIOTECA\n");
        printf("============================================\n");
        printf("Total de Livros (físicos no arquivo): %ld\n", num_registros);
        printf("1. Cadastrar Novo Livro\n");
        printf("2. Consultar Livro por ID\n");
        printf("3. Excluir Livro por ID\n"); // 📌 NOVA OPÇÃO
        printf("4. Gerar Relatório (.txt)\n"); // 📌 NOVA OPÇÃO
        printf("0. Sair e Fechar Arquivo\n");
        printf("Escolha uma opção: ");

        if (scanf("%d", &opcao) != 1) {
            opcao = -1; 
            limpaBuffer();
        } else {
            limpaBuffer();
        }

        switch (opcao) {
            case 1:
                cadastrar(arquivo, &num_registros);
                break;
            case 2:
                consultar(arquivo);
                break;
            case 3: // 📌 CHAMA A NOVA FUNÇÃO DE EXCLUSÃO
                excluir(arquivo, &num_registros);
                break;
            case 4: // 📌 CHAMA A NOVA FUNÇÃO DE RELATÓRIO
                gerar_relatorio(arquivo);
                break;
            case 0:
                printf("\nEncerrando o sistema. Dados salvos em %s.\n", NOME_ARQUIVO);
                break;
            default:
                printf("\nOpção inválida! Tente novamente.\n");
                break;
        }
    } while (opcao != 0);
}

// ------------------------------------------------
// Função principal
int main() {
    FILE *arquivo;

    // Tenta abrir o arquivo para leitura e escrita binária (rb+)
    arquivo = fopen(NOME_ARQUIVO, "rb+");

    if (arquivo == NULL) {
        // Se a abertura falhar, tenta criar com (wb+)
        arquivo = fopen(NOME_ARQUIVO, "wb+");
        if (arquivo == NULL) {
            fprintf(stderr, "Erro fatal: Não foi possível abrir ou criar o arquivo binário: %s\n", NOME_ARQUIVO);
            return 1;
        }
        printf("Arquivo binário \"%s\" criado com sucesso!\n", NOME_ARQUIVO);
    } else {
        printf("Arquivo binário \"%s\" aberto com sucesso.\n", NOME_ARQUIVO);
    }

    // Inicia o sistema
    menu(arquivo);

    // Fecha o arquivo ao sair do programa
    fclose(arquivo);
    return 0;
}