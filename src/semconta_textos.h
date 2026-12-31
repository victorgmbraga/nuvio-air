// TEXTOS DA BUILD SEM CONTA (semconta.h). So idioma.c inclui.
//
// Cada linha troca uma frase que fala da conta Nuvio pela que vale quando tudo
// fica nesta TV. A troca mora em i18n(), por onde passa todo texto desenhado,
// para as telas nao precisarem de um desvio cada. A frase nova que repete uma chave
// das tabelas de idioma e traduzida por elas; as outras trazem o ingles na terceira
// coluna, que vale em todo idioma que nao seja portugues.
#include "semconta.h"
static const char *const SEMCONTA_TXT[][3] = {
  { "Abre a lista de addons da sua conta, para ligar e desligar cada um nesta TV.",
    "Abre a lista de addons desta TV: adicionar pelo link, ligar, desligar e remover.",
    "Opens this TV's add-on list: add by link, turn on, turn off and remove." },
  { "Os addons vêm da sua conta Nuvio. Ligar e desligar aqui vale só nesta TV, até a próxima sincronização.",
    "Fica só nesta TV. OK liga ou desliga; a seta para a direita remove.",
    "Stays on this TV only. OK turns it on or off; the right arrow removes it." },
  { "Configure seus add-ons no celular, na sua conta Nuvio. A TV acompanha sozinha.",
    "Adicione um addon pelo link dele. Dá para colar do celular, sem digitar na TV.",
    "Add an add-on by its link. You can paste it from your phone, without typing on the TV." },
  { "Se isto não sair daqui, confira seus addons na conta.",
    "Buscando seus addons e o que você estava assistindo." },
  { "Nenhum addon nesta conta.", "Nenhum addon nesta TV.",
    "No add-ons on this TV." },
  { "Cada perfil tem os seus addons e o seu progresso, ou usa os do perfil principal. Ligue e desligue os addons da conta nesta TV.",
    "Adicione, ligue, desligue e remova os addons desta TV.",
    "Add, turn on, turn off and remove this TV's add-ons." },
  { "Scrapers em JavaScript dos repositórios de plugins do Nuvio, como mais uma fonte na lista, ao lado dos add-ons. Os repositórios vêm da sua conta. Desligado por padrão.",
    "Scrapers em JavaScript de repositórios de plugins, como mais uma fonte na lista, ao lado dos add-ons. Os repositórios são adicionados aqui e ficam nesta TV. Desligado por padrão.",
    "JavaScript scrapers from plugin repositories, as another source in the list, next to add-ons. Repositories are added here and stay on this TV. Off by default." },
  { "Remove o repositório desta TV e da sua conta. Remover o último deixa a lista vazia também na conta.",
    "Remove o repositório desta TV.",
    "Removes the repository from this TV." },
  { "já está na conta", "já está na lista" },

  { "Esta nota vem do MDBList e precisa da chave dele na sua conta Nuvio.",
    "Esta nota vem do MDBList e precisa da chave dele, no fim deste bloco.",
    "This rating comes from MDBList and needs its key, at the end of this section." },
  { "A chave vem da sua conta Nuvio ou do arquivo do pacote. Não dá para digitar nesta TV.",
    "Sua chave do MDBList, gratuita em mdblist.com/preferences. Fica só nesta TV e aparece mascarada.",
    "Your MDBList key, free at mdblist.com/preferences. It stays on this TV only and is shown masked." },
  { "Chave de API do Real-Debrid (real-debrid.com/apitoken). Só precisa se a sua conta Nuvio não a traz. Fica só nesta TV e aparece mascarada.",
    "Chave de API do Real-Debrid (real-debrid.com/apitoken). Fica só nesta TV e aparece mascarada.",
    "Real-Debrid API key (real-debrid.com/apitoken). It stays on this TV only and is shown masked." },
  { "Chave de API do TorBox. Só precisa se a sua conta Nuvio não a traz. Fica só nesta TV e aparece mascarada.",
    "Chave de API do TorBox. Fica só nesta TV e aparece mascarada.",
    "TorBox API key. It stays on this TV only and is shown masked." },
  { "Chave de API do Premiumize. Só precisa se a sua conta Nuvio não a traz. Fica só nesta TV e aparece mascarada.",
    "Chave de API do Premiumize. Fica só nesta TV e aparece mascarada.",
    "Premiumize API key. It stays on this TV only and is shown masked." },

  { "Conta Nuvio", "Nesta TV" },
  { "De onde vem a fileira de retomada. \"Todas as fontes\" usa a conta Nuvio e completa com o Trakt e, se estiver vinculado, com o Simkl.",
    "De onde vem a fileira de retomada. \"Todas as fontes\" usa o que foi visto nesta TV e completa com o Trakt e o Simkl, se estiverem vinculados.",
    "Where the resume row comes from. \"All sources\" uses what was watched on this TV and fills in from Trakt and Simkl, when linked." },
  { "Da conta", "Automático" },
  { "Idioma de toda a interface. Automático segue a sua conta e, sem ela, o idioma da TV. Não muda o idioma das legendas nem do áudio.",
    "Idioma de toda a interface. Automático segue o idioma da TV. Não muda o idioma das legendas nem do áudio.",
    "The language of the whole interface. Automatic follows the TV's language. It does not change subtitle or audio language." },
  { "Segunda legenda, mostrada no alto da tela junto com a principal. Só arquivos SRT/VTT dos addons. \"Da conta\" segue o que está no seu perfil.",
    "Segunda legenda, mostrada no alto da tela junto com a principal. Só arquivos SRT/VTT dos addons.",
    "Second subtitle, shown at the top of the screen together with the main one. Only SRT/VTT files from add-ons." },
  { "Idioma ligado sozinho quando o vídeo começa. Legendas dos addons aparecem em inglês e no idioma escolhido aqui. \"Da conta\" segue o que está no seu perfil.",
    "Idioma ligado sozinho quando o vídeo começa. Legendas dos addons aparecem em inglês e no idioma escolhido aqui.",
    "Language turned on automatically when the video starts. Add-on subtitles are listed in English and in the language picked here." },
  { "Usado quando o arquivo não tem o idioma de áudio principal. \"Da conta\" segue o que está no seu perfil.",
    "Usado quando o arquivo não tem o idioma de áudio principal.",
    "Used when the file does not have the main audio language." },
  { "Qual pacote de selos desenha a lista de fontes. Do Nuvio é o pacote que vem no app; os outros são os pacotes da sua conta (importados no Nuvio web) e os que você adiciona aqui. Vale para este perfil. Se nenhum selo do pacote combinar com a fonte, ela usa os selos do app.",
    "Qual pacote de selos desenha a lista de fontes. Do Nuvio Air é o pacote que vem no app; os outros são os que você adiciona aqui. Se nenhum selo do pacote combinar com a fonte, ela usa os selos do app.",
    "Which badge pack draws the source list. From Nuvio Air is the pack that ships with the app; the others are the ones you add here. If no badge in the pack matches the source, it uses the app's badges." },
  { "Adiciona um pacote de selos pelo link do JSON dele (no máximo 3 no total, contando os da conta). O pacote entra já escolhido.",
    "Adiciona um pacote de selos pelo link do JSON dele (no máximo 3). O pacote entra já escolhido.",
    "Adds a badge pack from the link to its JSON (3 at most). The pack comes in already chosen." },
  { "Tira desta TV o pacote escolhido. Pacote que veio da conta só se remove na conta, no Nuvio web.",
    "Tira desta TV o pacote escolhido.",
    "Removes the chosen pack from this TV." },
  { "A tela Descobrir do app web ainda não existe nesta TV. A escolha fica guardada na conta.",
    "A tela Descobrir do app web ainda não existe nesta TV.",
    "The web app's Discover screen doesn't exist on this TV yet." },

  { "Conta/perfil", "Só nesta TV" },
  { "Conta e serviços", "Serviços",
    "Services" },
  { "Conta e sistema", "Sistema" },
  { "Instalado na sua conta", "Instalado em Ajustes › Addons",
    "Installed in Settings › Add-ons" },

  { "Nenhuma coleção na sua conta Nuvio ainda", "Nenhuma coleção nesta TV",
    "No collections on this TV" },
  { "Grupo de coleções: uma pasta de atalhos para catálogos, montada na sua conta.",
    "Grupo de coleções: uma pasta de atalhos para catálogos.",
    "A collection group: a folder of catalog shortcuts." },
  { "A forma que a coleção tem na sua conta.", "A forma original da coleção.",
    "The collection's original shape." },
  { "Fica nesta TV e no seu perfil da conta, em todo aparelho onde você entrar.", "Fica guardada nesta TV.",
    "Kept on this TV." },
  { "A Lista do Nuvio fica nesta TV e no seu perfil da conta. O Trakt e o Simkl guardam também nas contas deles. Dá para mudar em Ajustes.",
    "A Lista do Nuvio Air fica só nesta TV. O Trakt e o Simkl guardam na sua conta, e a lista desta TV também é gravada. Dá para mudar em Ajustes.",
    "The Nuvio Air list stays on this TV only. Trakt and Simkl keep it in your account, and this TV's list is saved too. You can change this in Settings." },
  { "O título fica na Lista do Nuvio, nesta TV e no seu perfil da conta.",
    "O título fica na Lista do Nuvio Air, nesta TV.",
    "The title goes to the Nuvio Air list, on this TV." },

  // sem TV ao vivo, sem servidores pessoais, um perfil so
  { "Addons, debrid e servidores pessoais",
    "Addons, plugins e debrid",
    "Add-ons, plugins and debrid" },
  { "Addons e plugins, debrid e servidores pessoais.",
    "Addons, plugins e contas de debrid.",
    "Add-ons, plugins and debrid accounts." },
  { "Estilo da home, fileiras, Continuar assistindo, barra lateral e escolha de perfil.",
    "Estilo da home, fileiras, Continuar assistindo e barra lateral.",
    "Home layout, rows, Continue Watching and sidebar." },
  { "Perfil, sincronização, Trakt, Simkl e avisos",
    "Continuar assistindo e serviços conectados",
    "Continue Watching and connected services" },
  { "Perfil desta TV, sincronização, Trakt, Simkl e notificações.",
    "De onde vem o Continuar assistindo e os serviços conectados a esta TV.",
    "Where Continue Watching comes from and the services connected to this TV." },
  { "Restaurar o padrão deste perfil?",
    "Restaurar agora?",
    "Restore now?" },
  { "Restaurar o padrão deste perfil",
    "Restaurar o padrão",
    "Restore defaults" },
  { "Só as opções deste perfil",
    "Aparência, player, home e legendas" },
  { "Padrão restaurado para este perfil.",
    "Padrão restaurado.",
    "Defaults restored." },
  { "Só este perfil, nesta TV",
    "Só nesta TV" },
  { "Todos os perfis desta TV",
    "Só nesta TV" },
  { "Esta preferência participa dos ajustes do perfil. Nenhum serviço será desconectado.",
    "Nenhum serviço será desconectado.",
    "No services will be disconnected." },
  { "A mudança vale só para este perfil, nesta TV. Nenhum serviço será desconectado.",
    "Nenhum serviço será desconectado.",
    "No services will be disconnected." },
  { "A mudança vale para todos os perfis desta TV. Nenhum serviço será desconectado.",
    "Nenhum serviço será desconectado.",
    "No services will be disconnected." },
  { "Vale só nesta TV e neste perfil · não altera a Home dos outros aparelhos",
    "Vale só nesta TV",
    "Applies to this TV only" },
  { "Chips: uma fileira de botões, como sempre. Menu suspenso: escolha Filmes ou Séries e depois o catálogo numa lista. Barra central: uma pílula de vidro no centro do alto da tela. Páginas: um catálogo por página; Esquerda e Direita trocam de página. Vale para este perfil.",
    "Chips: uma fileira de botões, como sempre. Menu suspenso: escolha Filmes ou Séries e depois o catálogo numa lista. Barra central: uma pílula no centro do alto da tela. Páginas: um catálogo por página; Esquerda e Direita trocam de página.",
    "Chips: a row of buttons, as always. Drop-down: pick Movies or Series and then the catalog from a list. Center bar: a pill at the top center of the screen. Pages: one catalog per page; Left and Right change pages." },
  { "Na lateral: o menu fica na esquerda, como sempre. No topo: o menu vira uma barra no alto da tela e o conteúdo usa a largura toda. Para cima no primeiro item da tela chega à barra e Para baixo volta. Vale para este perfil.",
    "Na lateral: o menu fica na esquerda, como sempre. No topo: o menu vira uma barra no alto da tela e o conteúdo usa a largura toda. Para cima no primeiro item da tela chega à barra e Para baixo volta.",
    "On the side: the menu stays on the left, as always. At the top: the menu becomes a bar at the top of the screen and the content uses the full width. Up on the first item of the screen reaches the bar and Down goes back." },
  { "Oculta filmes já assistidos nas fileiras de descoberta. Busca e Biblioteca continuam mostrando todos. Vale para este perfil neste aparelho.",
    "Oculta filmes já assistidos nas fileiras de descoberta. Busca e Biblioteca continuam mostrando todos.",
    "Hides watched movies from discovery rows. Search and Library still show all movies." },
  { "Vale para coleções sem escolha própria neste perfil. Automático mantém a exibição original. Em Exibição, escolha Padrão para seguir este ajuste novamente.",
    "Vale para coleções sem escolha própria. Automático mantém a exibição original. Em Exibição, escolha Padrão para seguir este ajuste novamente.",
    "Applies to collections without their own view. Automatic keeps the original view. Choose Default under Display to follow this setting again." },
  { "Sem limite não vence pelo relógio. Outro vídeo, perfil, pouca memória, suspensão ou saída do app liberam o player.",
    "Sem limite não vence pelo relógio. Outro vídeo, pouca memória, suspensão ou saída do app liberam o player.",
    "No limit never expires by timer. Another video, low memory, suspension or app exit releases the player." },
  { "De onde o automático pode tocar: todas as fontes, só os add-ons instalados ou só os plugins ligados. Fica no seu perfil.",
    "De onde o automático pode tocar: todas as fontes, só os add-ons instalados ou só os plugins ligados.",
    "Where auto-play can pick from: all sources, installed add-ons only or enabled plugins only." },
  { "Com retomada rápida, guarda só o último título por até 3 horas. Trocar de perfil ou pouco espaço apagam o trecho.",
    "Com retomada rápida, guarda só o último título por até 3 horas. Pouco espaço apaga o trecho.",
    "With quick resume, keeps only the last title for up to 3 hours. Low space removes the downloaded part." },
  { "Vale para este perfil. Ao mudar, a fileira é remontada na hora.",
    "Ao mudar, a fileira é remontada na hora.",
    "On change, the row is rebuilt right away." },
  { "Sua chave de API do AllDebrid (alldebrid.com/apikeys). Com ela os torrents das fontes tocam pelo AllDebrid, que precisa de conta premium. Fica só nesta TV, aparece mascarada e vale no lugar da que vier da conta Nuvio.",
    "Sua chave de API do AllDebrid (alldebrid.com/apikeys). Com ela os torrents das fontes tocam pelo AllDebrid, que precisa de conta premium. Fica só nesta TV e aparece mascarada.",
    "Your AllDebrid API key (alldebrid.com/apikeys). With it, torrent sources play through AllDebrid, which needs a premium account. It stays on this TV only and is shown masked." },
  { "Buscar filmes, séries, pessoas e canais",
    "Buscar filmes, séries e pessoas",
    "Search movies, shows and people" },
  { "Buscar ou falar: filmes, séries, pessoas, canais",
    "Buscar ou falar: filmes, séries, pessoas",
    "Search or speak: movies, series, people" },
  { "Tipo: filmes, séries, coleções, canais",
    "Tipo: filmes, séries, coleções",
    "Type: movies, series, collections" },
  { "Ao mandar reproduzir, abre a lista de fontes em vez de escolher sozinho. Canal ao vivo não pergunta.",
    "Ao mandar reproduzir, abre a lista de fontes em vez de escolher sozinho.",
    "On Play, opens the source list instead of picking on its own." },
  { "Como a hora aparece no relógio, na tela de descanso, no fim do filme e no guia de TV: 18:30 ou 6:30 PM.",
    "Como a hora aparece no relógio e no fim do filme: 18:30 ou 6:30 PM.",
    "How the time shows on the clock and the movie end time: 18:30 or 6:30 PM." },
  { "Remove arquivos temporários. Mantém perfis, contas, progresso e addons.",
    "Remove arquivos temporários. Mantém addons, chaves, progresso e ajustes.",
    "Removes temporary files. Keeps add-ons, keys, progress and settings." },
  // sem o Guia de uso, sem procurar versao nova nem enviar registro
  { "Guia de uso, versão, atualização e registros",
    "Versão, dicas do controle e registros",
    "Version, remote tips and logs" },
  { "Versão instalada, atualização e envio de registros para a equipe do app.",
    "Versão instalada, dicas do controle, aviso legal e registros desta TV.",
    "Installed version, remote tips, legal notice and this TV's logs." },
  // o nome e "Nuvio Air" (NV_NUVIO_AIR)
  { "A fileira Herói mostra um único cartão do tamanho da fileira. Com este endereço, o título vem da curadoria do Nuvio Legacy (um JSON com imdb e texto); sem resposta, o primeiro título da fileira. Vazio desliga.",
    "A fileira Herói mostra um único cartão do tamanho da fileira. Com este endereço, o título vem da curadoria do Nuvio Air (um JSON com imdb e texto); sem resposta, o primeiro título da fileira. Vazio desliga.",
    "The Hero row shows a single card the width of the row. With this address, the title comes from the Nuvio Air curation (a JSON with imdb and text); without an answer, the first title of the row. Empty turns it off." },
  { "Nuvio Legacy é apenas um player. Não hospeda, armazena, indexa, envia nem distribui conteúdo.\nNão vem com fontes: tudo que toca vem de addons, listas, servidores e contas de terceiros que você escolhe.\nVocê é responsável pelo que adiciona e assiste e por ter direito de acesso onde mora.\nO projeto não controla, recomenda nem verifica addons, listas ou serviços e não fornece links para conteúdo sem licença.\nAvisos de direitos autorais devem ir a quem hospeda o conteúdo.\nNão é afiliado ao Stremio, ao Nuvio oficial, a serviços de streaming ou debrid, nem a fabricantes de TV.",
    "Nuvio Air é apenas um player. Não hospeda, armazena, indexa, envia nem distribui conteúdo.\nNão vem com fontes: tudo que toca vem de addons, listas, servidores e contas de terceiros que você escolhe.\nVocê é responsável pelo que adiciona e assiste e por ter direito de acesso onde mora.\nO projeto não controla, recomenda nem verifica addons, listas ou serviços e não fornece links para conteúdo sem licença.\nAvisos de direitos autorais devem ir a quem hospeda o conteúdo.\nNão é afiliado ao Stremio, ao Nuvio oficial, a serviços de streaming ou debrid, nem a fabricantes de TV.",
    "Nuvio Air is only a player. It does not host, store, index, upload or distribute content.\nIt ships with no sources: everything it plays comes from third-party add-ons, playlists, servers and accounts you choose.\nYou are responsible for what you add and watch and for having the right to access it where you live.\nThe project does not control, endorse or verify add-ons, playlists or services and provides no links to unlicensed content.\nCopyright notices should go to whoever hosts the content.\nIt is not affiliated with Stremio, official Nuvio, streaming or debrid services, or TV makers." },
  { "Nuvio Legacy é um player: addons e listas são de terceiros e você é responsável pelo que adiciona.\nAjustes › Sobre e ajuda › Aviso legal.",
    "Nuvio Air é um player: addons e listas são de terceiros e você é responsável pelo que adiciona.\nAjustes › Sobre e ajuda › Aviso legal.",
    "Nuvio Air is a player: add-ons and playlists are run by third parties and you're responsible for what you add.\nSettings › About and help › Legal notice." },
  { "Fonte: o Nuvio escolhe", "Fonte automática" },   // com "Nuvio Air" nao cabe no cartao
  { "Logo e abertura",
    "Abertura" },
  // sem interface de vidro e sem tela de descanso (NV_SEM_VIDRO, NV_SEM_DESCANSO)
  { "Cor, transparência, fonte, animações e relógio",
    "Cor, fonte, animações e relógio",
    "Color, font, animations and clock" },
  { "Cores e vidro",
    "Cores e fundo",
    "Colors and background" },
  { "O que fica atrás dos painéis. Arte: a imagem do título, nítida. Arte borrada: a imagem do título desfocada. Frost: superfície fosca tingida pela cor de destaque. Com a interface de vidro desligada os painéis são opacos e o efeito é pequeno.",
    "O que fica atrás dos painéis. Arte: a imagem do título, nítida. Arte borrada: a imagem do título desfocada. Frost: superfície fosca tingida pela cor de destaque.",
    "What sits behind the panels. Art: the title's image, sharp. Blurred art: the title's image, blurred. Frost: a matte surface tinted by the accent color." },
  { "O item em foco ganha um vidro tingido com a cor de destaque, em vez da barra cinza. O texto e os ícones continuam legíveis em qualquer cor.",
    "O item em foco ganha um fundo tingido com a cor de destaque, em vez da barra cinza. O texto e os ícones continuam legíveis em qualquer cor.",
    "The focused item gets a background tinted with the accent color instead of the gray bar. Text and icons stay readable on any color." },
  { "Com HDR ou Dolby Vision, a interface fica esbranquiçada. Automático reduz o branco em um quinto e adensa os vidros, só com HDR ativo. Onde o player não informa o HDR, não muda nada.",
    "Com HDR ou Dolby Vision, a interface fica esbranquiçada. Automático reduz o branco em um quinto, só com HDR ativo. Onde o player não informa o HDR, não muda nada.",
    "With HDR or Dolby Vision, the interface looks washed out. Automatic lowers the white by a fifth, only while HDR is active. Where the player does not report HDR, nothing changes." },
  { "Como o título de cada fileira da Home aparece. Clássico (padrão): só o texto. Ilha: numa pílula de vidro. Editorial: com uma linha de categoria acima. Acento: com um ponto de destaque. Vale só nesta TV.",
    "Como o título de cada fileira da Home aparece. Clássico (padrão): só o texto. Ilha: numa pílula. Editorial: com uma linha de categoria acima. Acento: com um ponto de destaque. Vale só nesta TV.",
    "How the title of each Home row appears. Classic (default): text only. Island: in a pill. Editorial: with a category line above. Accent: with an accent dot. This TV only." },
  { "O app fechou duas vezes seguidas logo depois de abrir. Nesta sessão ele roda sem vidro, 4K, tema imersivo e trailers, e com menos fileiras e itens. Seus ajustes salvos não mudaram.",
    "O app fechou duas vezes seguidas logo depois de abrir. Nesta sessão ele roda sem 4K, tema imersivo e trailers, e com menos fileiras e itens. Seus ajustes salvos não mudaram.",
    "The app closed twice in a row right after opening. This session it runs without 4K, the immersive theme and trailers, and with fewer rows and items. Your saved settings did not change." },
  { "O app continuou fechando mesmo no modo seguro. Gravei os ajustes seguros: sem vidro, 4K, tema imersivo e trailers, e com as fileiras e os itens de fábrica. Você pode mudar tudo de novo em Ajustes.",
    "O app continuou fechando mesmo no modo seguro. Gravei os ajustes seguros: sem 4K, tema imersivo e trailers, e com as fileiras e os itens de fábrica. Você pode mudar tudo de novo em Ajustes.",
    "The app kept closing even in safe mode. I saved the safe settings: no 4K, immersive theme or trailers, and the factory rows and items. You can change everything again in Settings." },
  // as frases de semconta.h, que nao trocam nenhuma
  { NV_LOCAL_TXT_NOVO, NV_LOCAL_TXT_NOVO,
    "Paste the link to the add-on's manifest.json. With \"Type on your phone\" you can paste several at once, separated by spaces." },
  { NV_LOCAL_TXT_TMDB, NV_LOCAL_TXT_TMDB,
    "Your TMDB API key (v3), free at themoviedb.org/settings/api. It brings cast photos, details, collections and recommendations. It stays on this TV only and is shown masked." },
  { NV_LOCAL_TXT_TMDB_R, NV_LOCAL_TXT_TMDB_R,
    "TMDB key" },
  { NV_LOCAL_TXT_REST, NV_LOCAL_TXT_REST,
    "Resets appearance, player, home and subtitles to factory defaults." },
  { NV_LOCAL_TXT_REST_T, NV_LOCAL_TXT_REST_T,
    "Restore settings" },
  { NV_LOCAL_TXT_REST_C, NV_LOCAL_TXT_REST_C,
    "Appearance, player, home and subtitles go back to factory defaults. Add-ons, keys, lists, what you watched and this TV's settings (4K, memory, language) don't change." },
  { NV_LOCAL_TXT_SEMSRV, NV_LOCAL_TXT_SEMSRV,
    "No services connected" },
};

// `ingles`: a terceira coluna, ou NULL quando quem traduz e a tabela de idiomas.
static const char *semConta(const char *s, const char **ingles) {
  unsigned i;
  *ingles = NULL;
  if (s) for (i = 0; i < sizeof SEMCONTA_TXT / sizeof *SEMCONTA_TXT; i++)
    if (s[0] == SEMCONTA_TXT[i][0][0] && !strcmp(s, SEMCONTA_TXT[i][0])) {
      *ingles = SEMCONTA_TXT[i][2];
      return SEMCONTA_TXT[i][1];
    }
  return s;
}

// O APP SE CHAMA "Nuvio Air" (NV_NUVIO_AIR). Nestas frases "Nuvio" e o app; a troca e
// feita DEPOIS da traducao, para valer nos outros idiomas sem mexer nas tabelas. Fora
// daqui ficam as que falam do servico (catalogo, plugins, comunidade, Nuvio oficial).
static const char *const NOME_APP[] = {
  "Automático: a grade do Nuvio; o teclado da TV abre pelo botão Teclado da TV ou com OK no campo. Do app: só a grade do Nuvio, o teclado da TV nunca abre sozinho. Do sistema: o teclado da TV abre direto em todo campo; Voltar mostra a grade. Vale só nesta TV.",
  "Do Nuvio",
  "Do Nuvio: o nome do título em cima e os logos de qualidade embaixo. Do addon: o nome e a descrição exatamente como o addon manda — para quem já formata o texto no AIOStreams. Logo do título: a logo do título no lugar do nome escrito.",
  "Em qualquer episódio, tenta primeiro a mesma fonte: a que você escolheu à mão neste título ou a que tocou (mesmo lançamento ou binge group do addon). Sem nada parecido, o Nuvio escolhe sozinho.",
  "Escolha uma marca alternativa para o Nuvio nesta TV. Um agradecimento a quem apoia o projeto.",
  "Ligado, a lista de fontes abre a cada play. Desligado, o Nuvio escolhe sozinho com as regras logo abaixo.",
  "Ligado, o Nuvio pode convidar você a votar numa enquete curta na ilha do relógio. Desligado, nenhuma aparece. A escolha fica na sua conta.",
  "Lista do Nuvio",
  "Salvar na Lista do Nuvio",
  "O que o Nuvio prioriza",
  "O símbolo que o Nuvio mostra na abertura e nas telas de entrada. Novo é o play em degradê; Clássico é a TV retrô de sempre. Vale só nesta TV.",
  "O teto de resolução das fontes que o Nuvio escolhe.",
  "Para digitar, continua o teclado do Nuvio: o da Samsung só abre por este botão.",
  "Procura agora uma versão nova do Nuvio. Se houver, abre o cartão com o que mudou e o botão de instalar. O app também confere sozinho a cada 6 horas.",
  "Quanto tempo o Nuvio espera os add-ons antes de escolher.",
  "Se o Nuvio te ajuda e você quiser apoiar quem faz o app, aponte a câmera do celular para um dos códigos. É opcional: nada muda no app.",
  "Nuvio %s",
  "Permita instalar apps do Nuvio e tente de novo",
  "Pronto. Reinicie o Nuvio para usar a versão nova.",
  "Em %s o Nuvio parou sem avisar. O registro daquela sessão (os últimos 200 KB do log, sem senhas nem chaves) ajuda a achar a causa. Quer enviar?",
  "Em %s o Nuvio parou sem avisar. Se quiser, envie o registro daquela sessão para ajudar a encontrar a causa.",
  "O título fica na Lista do Nuvio, nesta TV. Conecte o Trakt ou o Simkl em Ajustes para guardar também na sua conta.",
};

// `chave` e a frase em portugues; `r`, o que i18n() ia devolver. Cada par (frase,
// idioma) e montado uma vez e guardado: i18n() roda por linha desenhada, em varios fios,
// e quem chama guarda o ponteiro.
static const char *nomeApp(const char *chave, const char *r, int lg) {
  static char *pronta[sizeof NOME_APP / sizeof *NOME_APP][IDIOMA_N];
  unsigned i;
  if (lg < 0 || lg >= IDIOMA_N) return r;
  for (i = 0; i < sizeof NOME_APP / sizeof *NOME_APP; i++) {
    char *n, *nada = NULL, *d;
    const char *p, *q;
    size_t k = 0;
    if (chave[0] != NOME_APP[i][0] || strcmp(chave, NOME_APP[i])) continue;
    if ((n = __atomic_load_n(&pronta[i][lg], __ATOMIC_ACQUIRE)) != NULL) return n;
    for (p = r; (p = strstr(p, "Nuvio")) != NULL; p += 5) k++;
    if (!k || !(n = malloc(strlen(r) + 4 * k + 1))) return r;
    for (p = r, d = n; (q = strstr(p, "Nuvio")) != NULL; p = q + 5) {
      memcpy(d, p, (size_t)(q - p) + 5); d += q - p + 5;
      memcpy(d, " Air", 4); d += 4;
    }
    strcpy(d, p);
    if (__atomic_compare_exchange_n(&pronta[i][lg], &nada, n, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) return n;
    free(n);
    return nada;
  }
  return r;
}
