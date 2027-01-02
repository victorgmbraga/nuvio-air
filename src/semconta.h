// BUILD SEM CONTA NUVIO (NUVIO_TPK_SEM_CONTA=1 em tools/tpk.sh -> -DNV_SEM_CONTA).
//
// O app inteiro pergunta "ha sessao?" antes de gravar por perfil, mostrar a ilha,
// os lembretes ou a fila de vistos. Em vez de abrir um atalho em cada tela, esta
// build tem uma sessao FIXA (sessao.c): um usuario local, sem token e sem
// servidor. O que a conta guardaria fica em disco nesta TV:
//   addons   contacache CC_ADDONS_APLICADOS (sync.c), editados em addonsui.c
//   vistos   jornal contapend, que tambem semeia o "A seguir"
//   lista    salvos-p<N>.txt, como sempre foi
//   chaves   TMDB e MDBList digitadas em Ajustes
//
// NV_LOCAL e constante de compilacao: na build normal os desvios somem.
#ifndef NV_SEMCONTA_H
#define NV_SEMCONTA_H

#ifdef NV_SEM_CONTA
#define NV_LOCAL 1
#else
#define NV_LOCAL 0
#endif

// O QUE ESTA BUILD NAO TEM. O codigo continua no repositorio (e nas outras
// builds), mas aqui nao aparece em tela nenhuma, nao le credencial, nao abre fio e
// nao faz pedido de rede. Cada um corta na PORTA do modulo:
//   NV_SEM_TV      Guia, contas de IPTV, programacao, lembretes e canais de addon
//   NV_SEM_SERV    Jellyfin, Emby e Plex
//   NV_UM_PERFIL   sempre o perfil 1 (os arquivos -p1), sem escolha nem troca
#define NV_SEM_TV     NV_LOCAL
#define NV_SEM_SERV   NV_LOCAL
#define NV_UM_PERFIL  NV_LOCAL

// O NOME E A MARCA sao "Nuvio Air". As artes (nuvio-air-marca.png,
// nuvio-air-horizontal.png e o icone da TV) saem de tools/marca_nuvio_air.py; o logo
// Classico, que so existe com "Legacy" desenhado, nao aparece. Nos textos, "Nuvio" vira
// "Nuvio Air" quando e o app (NOME_APP em semconta_textos.h) e fica como esta quando e
// o servico: catalogo do Nuvio, plugins do Nuvio, Nuvio oficial.
#define NV_NUVIO_AIR  NV_LOCAL
#if NV_NUVIO_AIR
#define NV_NOME_APP   "Nuvio Air"
#else
#define NV_NOME_APP   "Nuvio"
#endif

// SEM GUIA DE USO E SEM BOAS-VINDAS: o app abre direto na Home. Nenhum cartao de
// "primeira vez" (o tour da 2.0, os explicadores e as dicas do controle, que se
// abriam sozinhos) entra em cena, e o Guia de uso sai de Ajustes com os dois cartoes
// que levavam a ele. Os avisos que nao apresentam nada (versao nova, lembrete, queda
// do app) seguem.
#define NV_SEM_GUIA   NV_LOCAL

// SEM INTERFACE DE VIDRO E SEM TELA DE DESCANSO.
//   NV_SEM_VIDRO     toda ilha, folha e botao sai na cor lisa. Alem de ajustes_vidro()
//                    valer 0, gfx_vidro() pinta solido: ha telas que chamam o material
//                    sem perguntar pelo ajuste. Nenhum desfoque do fundo e feito.
//   NV_SEM_DESCANSO  a tela parada nao escurece nem mostra vitrine ou relogio, e o app
//                    nao segura o protetor de tela da propria TV.
// O que ja estava gravado nos ajustes desta TV deixa de valer nos dois casos.
#define NV_SEM_VIDRO    NV_LOCAL
#define NV_SEM_DESCANSO NV_LOCAL

// SEM A ABA EXPLORAR: sai do menu, da opcao "Explorar na barra lateral" e do "Explorar a
// partir daqui" da pagina do titulo, que abria a mesma tela. app.c recusa a troca para ela.
#define NV_SEM_EXPLORAR NV_LOCAL

// MENOS BOTOES, a pedido do dono desta TV (02/01/2027):
//   NV_SEM_PROPORCAO  o video sai sempre em "Original": sem o botao do player, sem a tecla 0 e sem a
//                     "Proporcao padrao" de Ajustes. O modo que estava gravado deixa de valer.
//   NV_SEM_ARTE       sem "Trocar arte" no "..." da pagina do titulo. A arte ja escolhida fica.
//   NV_SEM_SINOPSE    sem "Ler sinopse" no mesmo menu. A do episodio (segurar OK nele) segue.
#define NV_SEM_PROPORCAO NV_LOCAL
#define NV_SEM_ARTE      NV_LOCAL
#define NV_SEM_SINOPSE   NV_LOCAL
//   NV_SEM_LEG2       uma legenda so: sem a segunda no player, na folha de legendas e em Ajustes.
//   NV_LEG_BRILHO     a "Opacidade" da legenda vira "Brilho": a letra escurece e segue inteira, em
//                     vez de deixar o filme aparecer atraves dela. Os quatro niveis sao os mesmos.
//   NV_SEM_LISTA      Ajustes so em Painel.
//   NV_SEM_P2P        nenhum torrent toca sem debrid, nem por servidor da rede.
//   NV_SO_TORBOX      de debrid, so o TorBox. Chave gravada de outro servico nao e usada.
//   NV_SO_NO_TOPO     o menu e sempre a barra no alto da tela (na Dinamica ele ja e).
#define NV_SEM_LEG2      NV_LOCAL
#define NV_LEG_BRILHO    NV_LOCAL
#define NV_SEM_LISTA     NV_LOCAL
#define NV_SEM_P2P       NV_LOCAL
#define NV_SO_TORBOX     NV_LOCAL
#define NV_SO_NO_TOPO    NV_LOCAL

// REPOUSO: com a tela parada, o app desenha um quadro a cada 83 ms em vez de 60 por
// segundo (repouso.h). So aqui porque so a S95D vai usar e provar isto; nas outras
// builds o laco de desenho e o de sempre.
#define NV_REPOUSO      NV_LOCAL

// SEM O CANAL DE AVISOS do projeto original (avisos.json no GitHub dele, a cada 30 min):
// fala de versoes e defeitos que nao sao os desta build. Os avisos locais seguem.
#define NV_SEM_CANAL    NV_LOCAL

// DESTAQUE PARADO COM A TELA COBERTA: sem o foco da janela (protetor de tela da TV, menu
// da TV) o carrossel da Home espera. Cada troca acordava o app (repouso.h) e abria uma arte
// de tela cheia que ninguem via.
#define NV_PAUSA_COBERTO NV_LOCAL

// UM QUADRO POR ATUALIZACAO DA TELA (passotela.h): com a TV a 50 Hz o movimento sai em
// passos iguais. So aqui porque so na S95D foi medido.
#define NV_PASSO_TELA   NV_LOCAL

// EFEITOS ENXUTOS: a arte de tela cheia da Home (parada e na troca) e o cartaz sem foco saem
// por programas que fazem por vertice a conta que os de sempre repetem em cada ponto da tela
// (gfx.c, VS_RAMPA). MEDIDO na S95D (Mali-G51), uma tela cheia: a troca de arte de 16,2 para
// 3,6 ms, a arte parada de 8,0 para 3,3, dezesseis cartazes de 4,8 para 2,3. Com a troca a 16 ms
// a Home andava a 50 quadros por segundo. So aqui porque so nela foi medido.
#define NV_EFEITO_ENXUTO NV_LOCAL

// EFEITOS PRONTOS EM DISCO (efeitodisco.h): os programas de desenho compilados numa abertura
// servem para as seguintes. Compilar os 52 custava 2,9 s da S95D, espalhados pelos primeiros
// segundos; carregar custa 50 ms. So aqui porque so nela foi medido.
#define NV_EFEITO_DISCO NV_LOCAL

// CONFERE O CERTIFICADO DE TODO SITE (tlsconf.h), menos os da rede de casa. So aqui porque so nesta
// TV se provou que os enderecos dos addons passam; as outras builds rodam em aparelhos de 2018.
#define NV_TLS_CONFERE  NV_LOCAL

// ABRIR MAIS DEPRESSA. MEDIDO na S95D em 01/01/2027, do OK ate a imagem: 6,6 a 14,9 s num filme,
// 15 a 26 s num episodio. So aqui porque so nela foi medido. Cada parte tem a sua chave:
//   NV_TB_RAPIDO   o TorBox responde em 2 etapas e nao em 4 ou 5 (debrid.c), e a lista inteira
//                  de fontes e conferida de uma vez, com a pagina do titulo aberta. Um torrent fora
//                  do TorBox custava 0,9 s cada, e o mylist logo apos criar as vezes dava 404 e o
//                  app desistia da fonte (Home Alone: recomecou com outra, 4 s perdidos).
//   NV_TB_TROCA    link do TorBox num servidor lento: pede o mesmo arquivo por outro (debrid.c). 1 em
//                  cada 4 arquivos caia num que entrega 60 Mbps, e nao 300.
//   NV_MKV_ANTES   o cabecalho do arquivo e lido ANTES de o player abrir, e nao depois: era assim
//                  que o episodio com legenda ASS abria duas vezes (video_tpk.c, 5 a 9 s).
//   NV_CDN_LIVRE   nenhum servidor do TorBox e conferido antes de abrir (cdnlink.c). A conferencia
//                  procura um redirecionamento, e o link que o TorBox da ja e o final: 0,3 a 2,9 s
//                  para nada. So os de final .st estavam isentos.
//   NV_PROXIMO_PRONTO  o link do proximo episodio e pedido um minuto antes da janela dele, e fica
//                  pronto para o OK (proximopreparo.c). No Android e o ajuste "Fazer buffer"; aqui
//                  so o link, sem baixar o video.
//   NV_RETOMA_EXATA  o video volta no segundo em que parou, e nao no comeco do ponto percentual
//                  (player.c): voltava 26 s num filme de 2h45 e 56 s noutro.
//   NV_DNS_LEMBRA  o endereco de cada site vale meia hora, e nao um minuto (rede.c): 1 consulta em
//                  12 levava 2 s, o prazo fixo da biblioteca quando a resposta se perde.
//   NV_FICHA_DUPLA a ficha do titulo e pedida ao mesmo tempo ao catalogo do Nuvio (em portugues, de
//                  0,3 a 8 s na primeira vez) e ao Cinemeta (em ingles, 0,03 s): a lista de episodios
//                  aparece com o primeiro, o portugues entra por cima mesmo atrasado (metaprov.c,
//                  descoberta.c) e retomar um episodio nao espera por ele (app.c). Era um depois do
//                  outro: 5 s de pagina vazia e, passando disso, o titulo em ingles por seis horas.
#define NV_TB_RAPIDO      NV_LOCAL
#define NV_TB_TROCA       NV_LOCAL
#define NV_MKV_ANTES      NV_LOCAL
#define NV_CDN_LIVRE      NV_LOCAL
#define NV_PROXIMO_PRONTO NV_LOCAL
#define NV_RETOMA_EXATA   NV_LOCAL
#define NV_DNS_LEMBRA     NV_LOCAL
#define NV_FICHA_DUPLA    NV_LOCAL

// Textos novos, de telas que so esta build tem. As frases que falavam da conta sao
// trocadas em i18n() (semconta_textos.h).
#define NV_LOCAL_TXT_NOVO   "Cole o link do manifest.json do addon. Com \"Digitar pelo celular\" dá para colar vários de uma vez, separados por espaço."
#define NV_LOCAL_TXT_TMDB   "Sua chave da API do TMDB (v3), gratuita em themoviedb.org/settings/api. Traz elenco com foto, ficha, coleções e recomendações. Fica só nesta TV e aparece mascarada."

#define NV_LOCAL_TXT_TMDB_R "Chave do TMDB"

#define NV_LOCAL_TXT_MARCA  NV_NOME_APP

// A pilula "Restaurar padrao" de Ajustes, no lugar da folha de perfil.
#define NV_LOCAL_TXT_REST   "Volta aparência, player, home e legendas ao padrão de fábrica."
#define NV_LOCAL_TXT_REST_T "Restaurar os ajustes"
#define NV_LOCAL_TXT_REST_C "Aparência, player, home e legendas voltam ao padrão de fábrica. Addons, chaves, listas, o que você assistiu e os ajustes desta TV (4K, memória, idioma) não mudam."
#define NV_LOCAL_TXT_SEMSRV "Nenhum serviço conectado"
// Na lista de addons, no lugar de "demorou ou nao respondeu": diz o que houve.
#define NV_LOCAL_TXT_CERT   "Certificado do site inválido: conexão recusada"

#define NV_LOCAL_USUARIO "local"
#define NV_LOCAL_TMDB    "chave-tmdb.txt"
#define NV_LOCAL_MDBLIST "chave-mdblist.txt"

#endif
