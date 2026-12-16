# Paleta de Cores Oficial · Sal & Cobalto

**Direção cromática aprovada pelo jogador em 13 de dezembro de 2026** para a interface, o HUD Bruma, o menu definitivo (**Farol · Sol da Foz**) e a leitura competitiva FPS/TPS do **Shadyport**.

## Tokens oficiais

| Papel | Nome | Hex | RGB | Uso principal |
| --- | --- | --- | --- | --- |
| Superfície / Noite | **Cobalto Noite** | `#0C1726` | `12, 23, 38` | Fundos translúcidos de painéis, véus de leitura, pré-carregamento e cartões de contexto. |
| Texto / Marfim | **Branco Sal** | `#FFFFFF` | `255, 255, 255` | Tipografia principal (`Bricolage Grotesque` / `Archivo Black`), mira, vida normal, munição e itens de menu. |
| Acento Principal | **Ciano Sinal** | `#4AD8E8` | `74, 216, 232` | Foco de navegação, barra deslizante, bússola Bruma, losango de objetivo (`◇`), anel de progresso e destaques ativos. |
| Alerta / Crítico | **Laranja Alerta** | `#FF6B3D` | `255, 107, 61` | Vida crítica, alertas de extração, avisos hostis e segunda barra de assinatura do wordmark `Shadyport`. |
| Aliados / Ativo | **Lima Tático** | `#B8F25A` | `184, 242, 90` | Aliados, indicador de servidor/estado ativo na Baía e deteção periférica instantânea. |
| Névoa / Secundário | **Névoa** | `#A8BDD0` | `168, 189, 208` | Legendas, metadados do servidor, direções secundárias da bússola e utilitários em espera. |

## Contraste e legibilidade FPS/TPS

- Todos os papéis de primeiro plano sobre **Cobalto Noite (`#0C1726`)** cumprem **WCAG AA / AAA**:
  - **Branco Sal** (`#FFFFFF`): **18,0:1** (AAA)
  - **Lima Tático** (`#B8F25A`): **13,8:1** (AAA)
  - **Ciano Sinal** (`#4AD8E8`): **10,6:1** (AAA)
  - **Névoa** (`#A8BDD0`): **9,6:1** (AAA)
  - **Laranja Alerta** (`#FF6B3D`): **6,8:1** (AA+)
- Em cenas exteriores de sol intenso (**Sol da Foz**), preservar sombra suave em **Cobalto Profundo (`#060D18`)** atrás do texto direto sobre a imagem.

## Menu definitivo e pré-carregamento aprovados

- **Menu de entrada:** **Farol · Sol da Foz** (cenário `Assets/Interface/Menu/T_Baia.png` → `/Game/Shadyport/Art/Menu/T_Baia`), com paralaxe suave, bruma costeira, bússola Bruma no topo, lista limpa à esquerda com barra deslizante **Ciano Sinal** e som ambiente do cais suave (`SFX_Harbour`).
- **Pré-carregamento:** abertura do **Lacre (`FU | GA`)** em Cobalto/Ciano/Laranja → **bolha de vidro com água realista a subir** e emblema **Lookout** (`Assets/Interface/Menu/T_Lookout.png` → `/Game/Shadyport/Art/Menu/T_Lookout`) ao centro → fade-in lento do fundo desde 0% → wipe da direita para a esquerda e entrada em fade-in suave das letras do menu.

## Implementação canónica no Unreal Engine 5.9

- **Base partilhada Bruma (Menu, Inventário e Provador):** [Source/Shadyport/UI/ShadyportBruma.h](../../Source/Shadyport/UI/ShadyportBruma.h) (`Ivory`, `Gold`, `Fog`, `Coral`, `Night`, `Lime`)
- **HUD em jogo (Canvas):** [Source/Shadyport/UI/ShadyportBrumaCanvas.h](../../Source/Shadyport/UI/ShadyportBrumaCanvas.h) (`Paper`, `Sand`, `Haze`, `Alarm`, `Night`, `Sea`)
- **Menu Farol e pré-carregamento:** [Source/Shadyport/UI/ShadyportGalleryUI.cpp](../../Source/Shadyport/UI/ShadyportGalleryUI.cpp)
- **Importador das texturas do menu:** [Tools/import_menu.py](../../Tools/import_menu.py)

## Variáveis CSS de referência (previews web)

```css
:root {
  --surface: #0C1726;
  --surface-deep: #060D18;
  --ink-ui: #FFFFFF;
  --accent: #4AD8E8;
  --alert: #FF6B3D;
  --poente: #B8F25A;
  --nascente: #A8BDD0;
}
```
