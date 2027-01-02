// A CONFERENCIA DO CERTIFICADO (NV_TLS_CONFERE, semconta.h): quando ela vale.
//
// rede.c so conferia quem recebe uma senha do app; o resto (catalogos, artes, fontes, legendas)
// aceitava qualquer certificado, e quem estivesse no caminho podia responder no lugar do site. O
// motivo escrito era uma TV de 2019 com as raizes de fabrica. O pacote leva as de hoje. MEDIDO na
// S95D (Tizen 9), 01/01/2027: 24 de 24 sites de addons, catalogos e artes passam com elas, e os de
// badssl.com (vencido, autoassinado, de outro nome, de raiz desconhecida) sao recusados.
//
// DUAS EXCECOES, as duas porque a recusa so quebraria:
//   - A REDE DE CASA. Um addon ou servidor no proprio PC ou NAS usa certificado feito em casa, que
//     ninguem de fora assina. Vale o ENDERECO escrito na URL, nunca o que o DNS responde: um nome
//     publico que aponte para dentro de casa continua conferido.
//   - RELOGIO ERRADO. Certificado tem data. Com o relogio da TV antes das proprias raizes (ligada sem
//     internet depois de muito tempo na tomada) todos pareceriam "ainda nao validos" e o app inteiro
//     ficaria mudo. A conferencia volta no pedido seguinte ao acerto.
//
// Funcoes puras, sem estado: tests/tlsconf.sh.
#ifndef NV_TLSCONF_H
#define NV_TLSCONF_H

// A data do pacote de raizes (deploy/app/art/discord-ca.pem, "as of"). O teste exige as duas iguais.
#define TLSCONF_RAIZES 1790305921LL   // 25/09/2026 03:12:01 GMT

int tlsconf_isenta(const char *url);         // 1 = rede de casa
int tlsconf_relogio(long long agora);        // 1 = da para conferir (`agora` = time(NULL))
const char *tlsconf_motivo(long codigo);     // CURLINFO_SSL_VERIFYRESULT, para o registro

#endif
