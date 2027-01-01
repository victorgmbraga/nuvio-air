// PASSO DA TELA: UM QUADRO POR ATUALIZACAO REAL DA TV.
//
// O GLView do DALi (Tizen 8/9) chama o app por um temporizador proprio de 1/60 s, que
// nao olha a tela. MEDIDO na S95D: a tela atualiza a cada 20,00 ms (50 Hz) enquanto o
// temporizador segue 16,67. Os quadros saiam em passos de 17, 17, 17, 17 e 33 ms, e cada
// um ficava 20 ms na tela: o movimento tremia, sem nenhum quadro perdido. Aqui o fio de
// desenho espera a atualizacao da tela (vblank, pela libtdm-client) antes de cada quadro,
// e o passo sai uniforme. O numero de quadros por segundo nao muda.
//
// SO QUANDO A TELA E MAIS LENTA QUE O TEMPORIZADOR. A 60 Hz os dois ja andam juntos e
// nada espera. A taxa que a API informa nao serve, nem o contador dos avisos (os dois dizem
// 60 com a tela a 50): um fio mede o tempo entre avisos seguidos, e de novo a cada 5 s.
//
// A FILA. Entre o app e a tela ha tres imagens; cheias, o GLView pula uma vez e todo
// quadro espera na fila. Ela nao esvazia sozinha com um quadro por atualizacao, entao
// quando ele pula uma vez cedemos uma atualizacao (no maximo uma por segundo).
//
// QUEM POE A TELA EM 50 HZ E O VIDEO: um de 25 ou 50 quadros por segundo muda a taxa da TV, e
// ela fica assim depois que ele acaba. Outro de 24, 30 ou 60 a traz de volta (medido na S95D). O
// host toca res/silencio.mp4, de 29,97, quando a tela esta lenta sem video (Program.cs).
//
// SEM RISCO DE TELA PRESA: a espera nunca passa de duas atualizacoes. Sem a biblioteca,
// ou com a conexao caida, o ritmo volta a ser o de sempre; sem resposta (tela apagada),
// idem, e tenta de novo de tempos em tempos.
#ifndef NV_PASSOTELA_H
#define NV_PASSOTELA_H

// As duas so podem ser chamadas do fio de desenho do framework.
void passotela_antes(void);           // antes do quadro: espera a tela
void passotela_depois(int trocou);    // depois: 1 = ha imagem nova para a tela

// 1 = a tela esta mais lenta que 60 Hz; 0 = a 60, ou nao se sabe. De qualquer fio.
int passotela_lenta(void);

#endif
