// DESCOBRIR DA BUSCA (buscadescobrir.h). Layout do Discover do Nuvio TV:
// titulo e "addon • tipo" no alto, tres caixas suspensas lado a lado e a grade
// de seis cartazes com o nome embaixo.
#include "buscadescobrir.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <math.h>
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "anim.h"
#include "layout.h"
#include "ajustes.h"
#include "idioma.h"
#include "catalogo.h"
#include "descoberta.h"
#include "posterprov.h"
#include "ponteiro.h"
#include "detail.h"
#include "vertudo.h"

#define BD_CAT_MAX 96
#define BD_GEN_MAX 64
#define BD_MARGEM  96.0f
#define BD_CAIXA_Y 136.0f
#define BD_CAIXA_H 72.0f
#define BD_CAIXA_GAP 24.0f
#define BD_LISTA_RH 48.0f
#define BD_GRADE_Y 244.0f
#define BD_COLUNAS 6
#define BD_COL_GAP 28.0f
#define BD_NOME_H  52.0f
#define BD_RAIO    14.0f

static DescCatalogo cats[BD_CAT_MAX];
static char gens[BD_GEN_MAX][128];
static int nCats, nGens, genObrig;
static int aberta, tipo, catSel, genSel = -1;
static char lembBase[NV_ADDON_URL_MAX], lembId[96];
static int zona, caixa, listaAberta, listaCursor;
static int foco, nItens, pedido = -1, sujo;
static unsigned revisao;
static float anim, focoAnim, scrollY, scrollAlvo, listaAnim;
static Uint32 catsEm;
static CatItem tmp;

static float larguraUtil(void) { return NV_TELA_W - 2.0f * BD_MARGEM; }
static float cardW(void) { return (larguraUtil() - (BD_COLUNAS - 1) * BD_COL_GAP) / BD_COLUNAS; }
static float cardH(void) { return cardW() * 1.5f; }
static float passoLinha(void) { return cardH() + BD_NOME_H; }
static GfxRect caixaRect(int i) {
  float w = (larguraUtil() - 2.0f * BD_CAIXA_GAP) / 3.0f;
  return (GfxRect){ BD_MARGEM + i * (w + BD_CAIXA_GAP), BD_CAIXA_Y, w, BD_CAIXA_H };
}

static const DescCatalogo *catAtual(void) {
  return catSel >= 0 && catSel < nCats ? &cats[catSel] : NULL;
}
static const char *generoPedido(void) {
  return genSel >= 0 && genSel < nGens ? gens[genSel] : "";
}
static int generoEhTodos(const char *g) {
  return !g || !g[0] || !strcasecmp(g, "None") || !strcasecmp(g, "All");
}

static void carregarGeneros(void) {
  const DescCatalogo *c = catAtual();
  nGens = genObrig = 0; genSel = -1;
  if (!c) return;
  nGens = desc_genero_opcoes(c->base, c->tipo, c->id, gens, BD_GEN_MAX);
  genObrig = nGens > 0 && desc_genero_obrigatorio(c->base, c->tipo, c->id);
  if (!genObrig) {
    int out = 0;
    for (int i = 0; i < nGens; i++) {
      if (generoEhTodos(gens[i])) continue;
      if (out != i) memcpy(gens[out], gens[i], sizeof gens[out]);
      out++;
    }
    nGens = out;
  }
  if (genObrig) genSel = 0;
}

static void pedir(void) {
  const DescCatalogo *c = catAtual();
  foco = 0; scrollY = scrollAlvo = 0.0f; nItens = 0; revisao = ~0u;
  if (!c) return;
  snprintf(lembBase, sizeof lembBase, "%s", c->base);
  snprintf(lembId, sizeof lembId, "%s", c->id);
  desc_vertudo_filtro_desde(c->base, c->tipo, c->id, generoPedido(), 0);
}

// Os catalogos do tipo; fica no lembrado (o ultimo pedido) se ele ainda
// existe. 1 quando o catalogo escolhido deixou de ser o lembrado.
static int carregarCats(void) {
  nCats = desc_catalogos_listar(tipo ? "series" : "movie", cats, BD_CAT_MAX);
  catsEm = SDL_GetTicks();
  catSel = nCats ? 0 : -1;
  for (int i = 0; i < nCats; i++)
    if (!strcmp(cats[i].base, lembBase) && !strcmp(cats[i].id, lembId)) { catSel = i; return 0; }
  return 1;
}

static void escolherTipo(int t) {
  if (t == tipo && nCats) return;
  tipo = t;
  lembBase[0] = lembId[0] = 0;
  carregarCats();
  carregarGeneros();
  pedir();
}
static void escolherCat(int i) {
  if (i < 0 || i >= nCats || i == catSel) return;
  catSel = i;
  carregarGeneros();
  pedir();
}
static void escolherGen(int i) {
  if (i == genSel) return;
  genSel = i;
  pedir();
}

void bdesc_abrir(void) {
  aberta = 1; zona = 0; caixa = 1; listaAberta = 0; pedido = -1; sujo = 0;
  anim = anim_politica_reduzida ? 1.0f : 0.0f;
  { int g = genSel, mudou = carregarCats();
    carregarGeneros();
    if (!mudou && g >= 0 && g < nGens) genSel = g; }
  pedir();
}
void bdesc_fechar(void) { aberta = 0; listaAberta = 0; }
int  bdesc_aberta(void) { return aberta; }

int bdesc_pediu_abrir(int *indiceCatalogo) {
  if (pedido < 0) return 0;
  if (indiceCatalogo) *indiceCatalogo = pedido;
  pedido = -1;
  sujo = 1;
  return 1;
}

// Itens da lista de cada caixa: Tipo 2, Catalogo nCats, Genero (Padrao) + nGens.
static int listaN(int cx) {
  if (cx == 0) return 2;
  if (cx == 1) return nCats;
  return nGens + (genObrig ? 0 : 1);
}
static int listaAtual(int cx) {
  if (cx == 0) return tipo;
  if (cx == 1) return catSel;
  return genObrig ? genSel : genSel + 1;
}
static const char *listaRotulo(int cx, int i) {
  if (cx == 0) return i18n(i ? "Série" : "Filme");
  if (cx == 1) return i >= 0 && i < nCats ? cats[i].nome : "";
  if (!genObrig) { if (i == 0) return i18n("Padrão"); i--; }
  if (i < 0 || i >= nGens) return "";
  { const char *pt = desc_genero_pt(gens[i]); return pt && pt[0] ? pt : gens[i]; }
}
static int caixaAtiva(int cx) { return listaN(cx) > (cx == 2 ? 1 : 0); }
static void listaEscolher(int cx, int i) {
  listaAberta = 0;
  if (cx == 0) escolherTipo(i);
  else if (cx == 1) escolherCat(i);
  else escolherGen(genObrig ? i : i - 1);
}
static void abrirLista(int cx) {
  if (!caixaAtiva(cx)) return;
  if (cx == 1 && SDL_GetTicks() - catsEm > 2000u && carregarCats()) { carregarGeneros(); pedir(); }
  caixa = cx; zona = 0; listaAberta = 1;
  listaCursor = listaAtual(cx);
  if (listaCursor < 0) listaCursor = 0;
  listaAnim = anim_politica_reduzida ? 1.0f : 0.0f;
}

static void abrirItem(int i) {
  if (i < 0 || i >= nItens || !desc_vertudo_item(i, &tmp)) return;
  if (!strncmp(tmp.imdb, "tmdb:", 5)) {
    desc_pedir_titulo_tmdb(atol(tmp.imdb + 5), !strcmp(tmp.tipo, "series") ? "tv" : "movie");
    sujo = 1;
    return;
  }
  { int idx = tmp.imdb[0] ? cat_indice_por_imdb(tmp.imdb) : -1;
    if (idx < 0) idx = cat_acrescentar(&tmp);
    if (idx >= 0) pedido = idx; }
}

static void moverGrade(int dc, int dr) {
  int c = foco % BD_COLUNAS, n;
  if (dr < 0 && foco < BD_COLUNAS) { zona = 0; caixa = c * 3 / BD_COLUNAS; return; }
  n = foco + dc + dr * BD_COLUNAS;
  if (dc && (c + dc < 0 || c + dc >= BD_COLUNAS)) return;
  if (n < 0) return;
  if (n >= nItens) { if (dr > 0 && foco / BD_COLUNAS < (nItens - 1) / BD_COLUNAS) n = nItens - 1; else return; }
  foco = n;
}

void bdesc_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!aberta || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) {
    if (listaAberta) listaAberta = 0;
    else if (zona == 1) zona = 0;
    else aberta = 0;
    return;
  }
  if (listaAberta) {
    int n = listaN(caixa);
    switch (k) {
      case SDLK_UP: if (listaCursor > 0) listaCursor--; break;
      case SDLK_DOWN: if (listaCursor < n - 1) listaCursor++; break;
      case SDLK_LEFT: case SDLK_RIGHT: listaAberta = 0; break;
      case SDLK_RETURN: case SDLK_KP_ENTER: if (!e->key.repeat) listaEscolher(caixa, listaCursor); break;
      default: break;
    }
    return;
  }
  if (zona == 0) {
    switch (k) {
      case SDLK_LEFT: if (caixa > 0) caixa--; break;
      case SDLK_RIGHT: if (caixa < 2) caixa++; break;
      case SDLK_DOWN: if (nItens > 0) { zona = 1; if (foco >= nItens) foco = 0; } break;
      case SDLK_RETURN: case SDLK_KP_ENTER: if (!e->key.repeat) abrirLista(caixa); break;
      default: break;
    }
    return;
  }
  switch (k) {
    case SDLK_LEFT: moverGrade(-1, 0); break;
    case SDLK_RIGHT: moverGrade(1, 0); break;
    case SDLK_UP: moverGrade(0, -1); break;
    case SDLK_DOWN: moverGrade(0, 1); break;
    case SDLK_RETURN: case SDLK_KP_ENTER: if (!e->key.repeat) abrirItem(foco); break;
    default: break;
  }
}

void bdesc_atualizar(float dt, Uint32 agora) {
  unsigned r;
  (void)agora;
  if (!aberta) return;
  anim = anim_politica_reduzida ? 1.0f : anim_mola(anim, 1.0f, dt, NV_MOLA_FOCO);
  listaAnim = anim_politica_reduzida ? (float)listaAberta
            : anim_mola(listaAnim, listaAberta ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  focoAnim = anim_mola(focoAnim, zona == 1 && !listaAberta ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  // De volta de um titulo: o "Ver tudo" pode ter usado o carregador no meio.
  // Mesmo catalogo com itens = nada acontece; outro = le o nosso de novo.
  if (sujo && !detail_aberto() && !vertudo_aberta()) {
    const DescCatalogo *c = catAtual();
    sujo = 0;
    if (c) desc_vertudo_filtro_desde(c->base, c->tipo, c->id, generoPedido(), 0);
  }
  if (!nCats && SDL_GetTicks() - catsEm > 600u) {
    carregarCats();
    if (nCats) { carregarGeneros(); pedir(); }
  }
  r = desc_vertudo_revisao();
  if (r != revisao) {
    revisao = r;
    nItens = desc_vertudo_n();
    if (foco >= nItens) foco = nItens > 0 ? nItens - 1 : 0;
    if (!nItens && zona == 1) zona = 0;
  }
  if (nItens && foco >= nItens - 2 * BD_COLUNAS && !desc_vertudo_fim() && !desc_vertudo_carregando())
    desc_vertudo_mais();
  { int lin = zona == 1 ? foco / BD_COLUNAS : 0;
    scrollAlvo = lin > 0 ? (lin - 0.35f) * passoLinha() : 0.0f;
    scrollY = anim_politica_reduzida ? scrollAlvo : anim_mola(scrollY, scrollAlvo, dt, NV_MOLA_FOCO * 0.7f); }
}

// --- DESENHO ------------------------------------------------------------------

static void pFocarCaixa(int a, int b) { (void)b; if (!listaAberta) { zona = 0; caixa = a; } }
static void pAbrirCaixa(int a, int b) { (void)b; if (listaAberta && caixa == a) listaAberta = 0; else abrirLista(a); }
static void pFocarLista(int a, int b) { (void)b; listaCursor = a; }
static void pEscolherLista(int a, int b) { (void)b; listaEscolher(caixa, a); }
static void pFocarCard(int a, int b) { (void)b; if (!listaAberta && a < nItens) { zona = 1; foco = a; } }
static void pAbrirCard(int a, int b) { (void)b; if (!listaAberta) { foco = a; abrirItem(a); } }

static void desenhaCartaz(GfxRect r, const char *url, float a) {
  float raio = BD_RAIO / r.h;
  GLuint tex = url && url[0] ? tex_obter_larg(url, r.w) : 0;
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    gfx_rect(r, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, raio, 0, 0, 0, a);
    gfx_tex_aspect_atual = 0.0f;
  } else if (url && url[0] && !tex_falhou(url))
    gfx_esqueleto(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
  else
    gfx_cor(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, a);
}

static void desenhaCaixa(int i) {
  static const char *const ROT[3] = { "Tipo", "Catálogo", "Gênero" };
  GfxRect r = caixaRect(i);
  int ativa = caixaAtiva(i), f = zona == 0 && caixa == i && !listaAberta, open = listaAberta && caixa == i;
  float a = ativa ? 1.0f : 0.45f;
  const char *valor = i == 0 ? listaRotulo(0, tipo)
                    : i == 1 ? (catAtual() ? catAtual()->nome : i18n("Nenhum catálogo"))
                    : listaRotulo(2, listaAtual(2) < 0 ? 0 : listaAtual(2));
  ajustes_ui_neutro(r, BD_RAIO, f || open ? 0.16f : 0.08f);
  if (f || open) ajustes_ui_foco_linha(r, BD_RAIO);
  { TxtLinha l = txt_linha_corta(TXT_AJ_MINI13, i18n(ROT[i]), 243, 242, 239, 255, r.w - 72.0f);
    TxtLinha v = txt_linha_corta(TXT_AJ_SEG, valor, 243, 242, 239, 255, r.w - 72.0f);
    txt_desenhar_alpha(l, r.x + 20.0f, r.y + 12.0f, 0.6f * a);
    txt_desenhar_alpha(v, r.x + 20.0f, r.y + r.h - 14.0f - v.h, a); }
  gfx_icone((GfxRect){ r.x + r.w - 44.0f, r.y + (r.h - 24.0f) * 0.5f, 24.0f, 24.0f },
            open ? "aj_chevron-up" : "aj_chevron-down", 0.95f, 0.95f, 0.94f, a);
  ponteiro_alvo(r.x, r.y, r.w, r.h, pFocarCaixa, pAbrirCaixa, i, 0);
}

static void desenhaLista(void) {
  GfxRect cx = caixaRect(caixa);
  int n = listaN(caixa), vis, prim, cur = listaCursor;
  float y0 = cx.y + cx.h + 8.0f, maxVis = (NV_TELA_H - y0 - 40.0f - 16.0f) / BD_LISTA_RH;
  const float g = gfx_opacidade_grupo;
  if (listaAnim < 0.01f || n <= 0) return;
  vis = (int)maxVis; if (vis > 10) vis = 10; if (vis > n) vis = n; if (vis < 1) vis = 1;
  prim = cur - vis / 2; if (prim > n - vis) prim = n - vis; if (prim < 0) prim = 0;
  gfx_opacidade_grupo = g * listaAnim;
  { GfxRect p = { cx.x, y0 - (1.0f - listaAnim) * 12.0f, cx.w, vis * BD_LISTA_RH + 16.0f };
    ajustes_ui_ilha(p, BD_RAIO, 1);
    for (int i = prim; i < prim + vis; i++) {
      GfxRect rr = { p.x + 8.0f, p.y + 8.0f + (i - prim) * BD_LISTA_RH, p.w - 16.0f, BD_LISTA_RH };
      int sel = i == cur, atual = i == listaAtual(caixa), t = sel ? 24 : 240;
      if (sel) gfx_cor(rr, 10.0f / rr.h, 0.96f, 0.96f, 0.95f, 0.95f);
      { float extra = 0.0f;
        if (caixa == 1 && cats[i].addon[0]) {
          TxtLinha ad = txt_linha_corta(TXT_AJ_MINI13, cats[i].addon, t, t, t, 255, 220.0f);
          txt_desenhar_alpha(ad, rr.x + rr.w - 16.0f - ad.w, rr.y + (rr.h - ad.h) * 0.5f, sel ? 0.7f : 0.45f);
          extra = ad.w + 24.0f;
        }
        { TxtLinha l = txt_linha_corta(atual ? TXT_AJ_NOME : TXT_AJ_SEG, listaRotulo(caixa, i), t, t, t, 255,
                                       rr.w - 32.0f - extra);
          txt_desenhar_alpha(l, rr.x + 16.0f, rr.y + (rr.h - l.h) * 0.5f, 1.0f); } }
      ponteiro_alvo(rr.x, rr.y, rr.w, rr.h, pFocarLista, pEscolherLista, i, 0);
    }
    if (vis < n) {   // barra de rolagem fina, como a do Nuvio TV
      float trilho = p.h - 24.0f, alt = trilho * vis / n, y = p.y + 12.0f + (trilho - alt) * prim / (n - vis);
      gfx_cor((GfxRect){ p.x + p.w - 6.0f, y, 3.0f, alt }, 0.5f, 1, 1, 1, 0.35f);
    } }
  gfx_opacidade_grupo = g;
}

static void desenhaGrade(void) {
  float w = cardW(), h = cardH(), passo = passoLinha();
  float topo = BD_GRADE_Y, base = NV_TELA_H;
  int carregando = desc_vertudo_carregando();
  gfx_recorte(0.0f, topo - 24.0f, NV_TELA_W, base - topo + 24.0f);
  if (!nItens) {
    if (carregando || !catAtual()) {
      for (int i = 0; i < 2 * BD_COLUNAS && catAtual(); i++) {
        GfxRect r = { BD_MARGEM + (i % BD_COLUNAS) * (w + BD_COL_GAP), topo + (i / BD_COLUNAS) * passo, w, h };
        gfx_esqueleto(r, BD_RAIO / r.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
      }
      if (!catAtual()) {
        TxtLinha m = txt_linha_corta(TXT_AJ_SEG, i18n("Nenhum catálogo deste tipo nos addons ativos."),
                                     243, 242, 239, 255, larguraUtil());
        txt_desenhar_alpha(m, BD_MARGEM, topo + 16.0f, 0.6f);
      }
    } else {
      TxtLinha m = txt_linha_corta(TXT_AJ_SEG, desc_vertudo_erro()
                                   ? i18n("Não foi possível carregar este catálogo.")
                                   : i18n("Nenhum título neste catálogo."), 243, 242, 239, 255, larguraUtil());
      txt_desenhar_alpha(m, BD_MARGEM, topo + 16.0f, 0.6f);
    }
    gfx_sem_recorte();
    return;
  }
  { int lin0 = (int)floorf(scrollY / passo) - 1, lin1 = (int)ceilf((scrollY + base - topo) / passo) + 1;
    if (lin0 < 0) lin0 = 0;
    for (int i = lin0 * BD_COLUNAS; i < nItens && i < lin1 * BD_COLUNAS; i++) {
      GfxRect r = { BD_MARGEM + (i % BD_COLUNAS) * (w + BD_COL_GAP), topo + (i / BD_COLUNAS) * passo - scrollY, w, h };
      int f = zona == 1 && i == foco && !listaAberta;
      float k = f ? focoAnim : 0.0f;
      if (!desc_vertudo_item(i, &tmp)) continue;
      { GfxRect d = r;
        float s = 1.0f + 0.05f * k;
        d.w = r.w * s; d.h = r.h * s; d.x = r.x - (d.w - r.w) * 0.5f; d.y = r.y - (d.h - r.h) * 0.5f;
        desenhaCartaz(d, posterprov_card_addon(tmp.origem, tmp.imdb, tmp.tmdb, tmp.tipo, tmp.poster), 1.0f);
        if (k > 0.01f) gfx_rect(d, 0, GFX_ANEL, 0, 3.0f / d.h, 0, BD_RAIO / d.h, 1, 1, 1, 0.95f * k); }
      { TxtLinha l = txt_linha_corta(TXT_AJ_MINI13, tmp.titulo, 243, 242, 239, 255, w);
        txt_desenhar_alpha(l, r.x + 2.0f, r.y + h + 10.0f + 4.0f * k, f ? 1.0f : 0.8f); }
      ponteiro_alvo(r.x, r.y, r.w, r.h + BD_NOME_H, pFocarCard, pAbrirCard, i, 0);
    } }
  gfx_sem_recorte();
}

void bdesc_desenhar(Uint32 agora) {
  const float g = gfx_opacidade_grupo;
  (void)agora;
  if (!aberta) return;
  gfx_opacidade_grupo = g * anim;
  { TxtLinha t = txt_linha(TXT_ILHA_TITULO, i18n("Descobrir"), 243, 242, 239, 255);
    char sub[192];
    const DescCatalogo *c = catAtual();
    snprintf(sub, sizeof sub, "%s%s%s", c && c->addon[0] ? c->addon : "", c && c->addon[0] ? " \xe2\x80\xa2 " : "",
             i18n(tipo ? "Série" : "Filme"));
    txt_desenhar_alpha(t, BD_MARGEM, 44.0f, 1.0f);
    { TxtLinha s = txt_linha_corta(TXT_ILHA_SUB, sub, 243, 242, 239, 255, larguraUtil());
      txt_desenhar_alpha(s, BD_MARGEM, 50.0f + t.h, 0.55f); } }
  desenhaGrade();
  for (int i = 0; i < 3; i++) desenhaCaixa(i);
  if (listaAberta || listaAnim > 0.01f) desenhaLista();
  gfx_opacidade_grupo = g;
}
