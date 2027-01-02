// EFEITOS PRONTOS EM DISCO.
//
// O driver compila cada programa de desenho (gfx.c) na primeira vez que o app abre, e de novo em
// toda abertura: a TV nao tem cache proprio. MEDIDO na S95D (Mali-G51): 28 a 106 ms cada, 2,9 s
// os 52, e era esse o engasgo dos primeiros segundos. O driver entrega o programa ja montado
// (OES_get_program_binary) e o aceita de volta em 1 ms. Aqui ele fica num arquivo so, ao lado
// dos ajustes: a primeira abertura depois de instalar compila como sempre, as outras so carregam.
//
// QUANDO NAO VALE. Cada programa leva a soma do proprio codigo: mudou o shader, so ele compila.
// O arquivo leva a do driver: a TV atualizou, tudo compila. Uma soma do conteudo recusa arquivo
// cortado ou estragado, e o proprio driver ainda confere o que recebe. Se a sessao anterior caiu,
// o arquivo e apagado antes de ser lido: um driver que nao goste dele custa UMA abertura.
//
// Todas as funcoes sao do fio do contexto de GL. Sem a extensao, ou sem pasta de dados, nenhuma
// faz nada e o app compila como sempre.
#ifndef NV_EFEITODISCO_H
#define NV_EFEITODISCO_H

// Le o arquivo. `achar` devolve a funcao de GL pelo nome. `confia` 0 = apaga sem ler.
void efeitodisco_iniciar(const char *arquivo, void *(*achar)(const char *nome), int confia);

// A chave de um programa: o texto dos dois shaders.
unsigned long long efeitodisco_chave(const char *vs, const char *fs);

// O programa do `modo`, ja ligado, ou 0 (compile). Os uniforms nascem zerados, como apos um link.
unsigned efeitodisco_abrir(int modo, unsigned long long chave);

// Em volta do glLinkProgram de quem compilou: pede ao driver que o programa possa ser lido, e le.
void efeitodisco_antes_do_link(unsigned prog);
void efeitodisco_guardar(unsigned prog, int modo, unsigned long long chave);

// Grava o que ja tem, num fio proprio, e continua. Sem nada novo nao faz nada.
void efeitodisco_gravar(void);

// Nao ha mais programa a montar: grava se algo mudou, sem o que ninguem pediu, e solta a memoria.
void efeitodisco_fechar(void);

#endif
