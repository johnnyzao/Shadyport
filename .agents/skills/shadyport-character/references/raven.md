# Da Fit 12 ao jogo

## Onde se perdeu qualidade

- Compara frente, perfis, três quartos, topo e nuca. Mantém distância, lente, pose e exposição comparáveis. Usa as vistas adicionais para procurar falhas mesmo quando não existe referência correspondente. Confirma a silhueta antes do detalhe.
- Na Raven, a camada interpolada preenche a risca e a coroa. Preserva os fios principais, o volume e a superfície contínua atrás. Evita recortar um buraco à volta da orelha. Algumas mechas finas cruzam a parte superior e deixam ver o contorno. Inspeciona contra fundos claros e escuros, com o cabelo da camada inferior visível e oculto.
- Compara as curvas no Blender e o Groom Alembic no Unreal. Mede contagens, raio, unidades em centímetros, UV das raízes, orientação e pivô no osso head. A Raven tinha 52 971 fios e 480 guias. Recalcula para cada penteado. A simulação puxava a franja e a nuca. O resultado aprovado usa Rigid12 preso à cabeça. Só volta a testar físicas se pedidas, numa cópia, comparando repouso, rotação e paragem.
- Antes de texturas novas consulta a biblioteca de materiais e Content. Identifica mapas pelas ligações dos nós. Verifica cor em sRGB, normal e ORM como dados, canais e orientação. Compara pele sob luz neutra e no jogo, ajustando rugosidade, normal e dispersão. Preserva íris distintas, olho velado, cicatriz, coração e lábios escuros da Raven. Evita incorporar sombras da iluminação na cor. Espera pela compilação dos shaders.

## Exportação de corpo fixo

Usa apenas com cópia Blender Humanoit compatível em pose de referência no fotograma 1. Confirma Skeleton, Fitted body, Right eye, Left eye, Individual brow hairs, Articulated lashes e Teeth. Verifica a pose antes da conversão. Não uses esta exportação para preservar morphs editáveis ou animação facial. O corpo é avaliado e as peças faciais ficam rígidas na cabeça. O cabelo, as texturas e a roupa seguem separados.

~~~powershell
blender -b "$copiaBlend" --python-exit-code 1 -P "$tools/export_body.py" -- output/male-01
~~~

O script usa o SK_Rua_F ou SK_Rua_M local, transfere pesos para o ancestral compatível, normaliza até oito influências e recusa vértices do corpo sem correspondência. Gera FBX e relatório JSON junto da ficha. Verifica seis materiais, escala, pivôs, UV e pesos após reimportar. A prova feminina da Raven deu 168 949 vértices, 88 ossos e zero sem pesos. Estes números não são limites para outras personagens.

## Prova Unreal

Consulta ShadyportStreet.cpp, ShadyportStreetRunner.cpp, ShadyportFitting.cpp e ShadyportWearPack.cpp em Source/Shadyport. Conserva SK_Ladrao como líder invisível das poses e impactos. Usa o seguimento existente. A Raven privada usa /FitLab/ em WITH_EDITOR. Testa também a ausência do conteúdo. Não copies a seleção feminina como identificador de uma personagem nova.

A correia Fit12 usa uma peça própria. Inferir a base pelo sufixo _F selecionou a correia masculina e causou 4,6 cm de penetração. Usa a identidade da malha. Mede ombros, costas e contacto com o braço. Revê Tests/duffel.py check, amplitudes e pele de forma independente. Compara com a base antes de atribuir regressões. Nunca executes um gerador que escreve em Assets sem verificar o destino.

Para o Unreal usa Development, fila e Tools/Testar.py conforme Desenvolvimento.md. Usa -RenderOffscreen, -unattended, -NoSaveConfig, -NoSteam, -NoShadyportFicha e diretórios -UserDir e -abslog distintos em output por execução. Não uses o perfil real.

1. Em /Game/Shadyport/Maps/Menu usa -ShadyportWardrobe -RavenShots=<pasta-absoluta> para regressão da Raven. Confirma os nove passos e o Rua.ini de teste. Para outra identidade adapta a prova à seleção real. O teste Raven sozinho não prova uma personagem nova.
2. Copia apenas o Rua.ini de teste para Saved/Rua.ini do novo UserDir. Em /Game/Shadyport/Maps/TestZone?Admin?Parque?Profile=1?Kit usa -ShadyportPoseMotionTest -PoseWeapon=0 -PosePack=5 -PoseShots=<pasta-absoluta> -UseFixedTimeStep -FPS=30. Revê as poses fotograma a fotograma e identifica o jogador local. Se for pedido desempenho mede em execução separada sem passo fixo, com câmara e resolução iguais, após aquecimento.
3. Passa os logs frescos ao verificador. Substitui os marcadores pelos da aparência e do equipamento realmente esperados. Confirma que pertencem ao jogador local, pois os logs podem incluir bots. O verificador procura sinais textuais e não associa atores.

~~~powershell
python "$tools/character.py" logs $wardLog $matchLog --identity 'RAVEN body=SK_Fit12 hair=Rigid12 match=1' --equipment 'FIT12 pack strap=SK_Fit12Strap'
~~~
