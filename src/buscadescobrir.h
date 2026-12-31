// DESCOBRIR DA BUSCA: a pagina que o botao da bussola abre, como o Discover do
// Nuvio TV. Tres caixas no alto (Tipo, Catalogo, Genero), cada uma com a sua
// lista suspensa, e a grade de cartazes do catalogo escolhido logo abaixo,
// que recarrega a cada troca. O carregamento e o da grade "Ver tudo"
// (desc_vertudo_*): as duas nunca ficam abertas juntas.
#ifndef NV_BUSCADESCOBRIR_H
#define NV_BUSCADESCOBRIR_H
#include <SDL2/SDL.h>

void bdesc_abrir(void);
void bdesc_fechar(void);
int  bdesc_aberta(void);
void bdesc_evento(const SDL_Event *e);
void bdesc_atualizar(float dt, Uint32 agora);
void bdesc_desenhar(Uint32 agora);
// Indice no catalogo global do titulo escolhido na grade; 1 uma vez por OK.
int  bdesc_pediu_abrir(int *indiceCatalogo);
#endif
