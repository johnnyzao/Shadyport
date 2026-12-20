# Materiais partilhados do Shadyport

Pesquisa pelo uso ou nome com `rg -i "asfalto|alcatrão" Assets/Partilhados/Materiais/README.md`. Abre a pasta pela ligação ou consulta os caminhos e hashes no [catálogo JSON](catalogo.json). Antes de criar uma textura, testa a base mais próxima à escala de jogo. Experimenta primeiro uma instância com ajuste de cor, rugosidade, escala ou máscara. Se faltar uma superfície, regista a lacuna e acrescenta a nova família com origem, licença, escala, receita, canais e hashes. Preserva as versões anteriores.

## Doca 07

Conjuntos aprovados para reutilização a 20 de dezembro de 2026. A escala é a largura de projeção na cena, em metros. A configuração de cada mapa no Unreal ainda requer validação.

| Material e pasta | Uso e pesquisa | Escala (m) | Origem |
|---|---|---:|---|
| [Alcatrão](Doca07/road/) | asfalto estrada rua piso | 3 | [Poly Haven · asphalt_02](https://polyhaven.com/a/asphalt_02) · CC0 |
| [Calçada](Doca07/sidewalk/) | passeio pavimento pedra | 2 | [Poly Haven · cobblestone_floor_04](https://polyhaven.com/a/cobblestone_floor_04) · CC0 |
| [Granito dos lancis e varandas](Doca07/stone/) | pedra clara lancil varanda | 0.8 | Procedural · sources.py + VTD |
| [Reboco](Doca07/wall/) | fachada parede estuque | 3 | [Poly Haven · plastered_wall](https://polyhaven.com/a/plastered_wall) · CC0 |
| [Molduras e peitoris claros](Doca07/ivory/) | pedra clara cantaria janela moldura | 1.5 | [Poly Haven · plastered_wall](https://polyhaven.com/a/plastered_wall) · CC0 |
| [Caixilhos e rodapé pintado](Doca07/navy/) | janela metal azul caixilho | 1 | VTD · aço pintado |
| [Vidro das janelas](Doca07/glass/) | janela vidraça opaco | 1.6 | Procedural · sources.py + VTD |
| [Portão](Doca07/gate/) | garagem chapa metal | 2 | VTD · aço pintado |
| [Candeeiro, grades e tubos](Doca07/lamp/) | poste guarda grade tubo ferro | 1 | VTD · aço pintado |
| [Aço das ferragens](Doca07/steel/) | puxador abraçadeira metal inox | 1 | Procedural · sources.py + VTD |
| [Pintura amarela dos pilaretes](Doca07/paint/) | pilarete poste amarelo | 1 | VTD · aço pintado |
| [Linha amarela](Doca07/stripe/) | sinalização faixa estrada | 1 | Procedural · sources.py + VTD |
| [Marcas brancas](Doca07/white/) | sinalização faixa estrada | 1 | Procedural · sources.py + VTD |
| [Lona dos toldos](Doca07/ochre/) | tecido toldo laranja | 0.55 | Procedural · sources.py + VTD |
| [Borracha](Doca07/rubber/) | pneu vedação | 1 | Procedural · sources.py + VTD |
| [Difusor](Doca07/light/) | luz luminária candeeiro | 1 | Procedural · sources.py + VTD |

## Como reutilizar

- Todos os mapas da Doca 07 têm 1024 × 1024. Usa `basecolor` em sRGB e os dados em modo linear. Para Unreal usa `dx` diretamente. Para Blender e glTF usa `normal` OpenGL. Não voltes a inverter o verde de `dx`.
- Em `orm`, R é oclusão, G rugosidade e B metalicidade. Os canais separados `roughness` e `metallic` são alternativas. Evita importar duplicados.
- O reboco e os peitoris usam a mesma base com parâmetros distintos. O alcatrão mistura duas projeções para disfarçar a fissura repetida. O vidro é opaco e recebe um gradiente. As cinco propostas variam parâmetros da cena. Consulta os nós e valores em [render.py](Doca07/Fontes/render.py).

## Proveniência

Os mapas são autónomos. As receitas de cada pasta e as [fontes](Doca07/Fontes/) documentam o estudo de 20 de dezembro de 2026. Os scripts originais pressupõem a estrutura de trabalho da Doca 07, incluindo a cena Blender para os renders. Corre-os apenas numa cópia de trabalho. Para as bases procedurais usa [sources.py](Doca07/Fontes/sources.py) com NumPy, Pillow e SciPy. Para compor, junta a receita, as fontes correspondentes e o plano flat no diretório de trabalho do [VibeTextureDesigner 0.1.0](https://github.com/ViniCortez/VibeTextureDesigner/tree/cd2ed2f5855dc8ad30f9e803f1d6fb8758ac8a28) (MIT). Os três scans da Poly Haven são CC0 1.0, com URLs e ficheiros de origem nos JSON de Fontes. Os restantes materiais foram preparados no projeto.

Ver [regras de materiais](../../../Docs/Regras/Assets.md#texturas-pbr-com-vibetexturedesigner).
