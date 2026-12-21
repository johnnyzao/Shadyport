---
name: shadyport-customization
description: Adicionar ou ajustar opções independentes de cabelo, barba, sobrancelhas, maquilhagem, olhos, tatuagens, cicatrizes e pele em personagens existentes do Shadyport, incluindo a preparação de variantes da Raven e a validação no Vestuário.
---

# Personalização de personagens

Lê AGENTS.md e as regras aplicáveis na raiz. Confirma a base, a opção pedida e se a entrega envolve apenas o recurso, o provador ou também a partida. Para uma personagem nova usa shadyport-character. Para roupa ou acessórios usa shadyport-wardrobe. Antes de produzir recursos aplica shadyport-graphics e a rota de Assets.md, incluindo a consulta dos materiais existentes. Mantém os originais e derivados licenciados em armazenamento privado local. Nunca os envies a serviços externos, ao Git público ou ao pacote. A skill não autoriza gastos. Para operações Tripo pagas ou incertas segue o bloqueio por operação de AGENTS.md. Antes de uma preview ou decisão de direção artística segue Previews.md, com autorização explícita e Astra 6.3 low.

## Determinar o que pode mudar

Consulta Assets/Characters/Models/Street/README.md e EvelynMercer.json. Em Source/Shadyport/Visuals/Characters/ lê ShadyportStreet.h e .cpp, ShadyportFitting.cpp e os consumidores em Gameplay/Modes/Gallery. Segue Options, Limit, Check, Apply e Wear até ao resultado visível.

Raven é EvelynMercer, Fit12 privada. A aparência predefinida mantém o material original. Usa HideHair, HideHeart, HideScar, HideMakeup e HideArm para retirar elementos da Raven. O valor zero preserva o elemento. O cabelo é Rigid12. Na Raven, HideScar também repõe a íris azul no olho esquerdo. O olho branco e a cicatriz formam uma só opção. Os três controlos faciais requerem /FitLab/M_RavenLayers. A tatuagem do braço direito usa /FitLab/M_RavenArmLayers e conserva as definições do rosto. Verifica as texturas de cor, normal e controlo de ambos. Corre a prova -RavenShots com -RavenModules para validar as 32 combinações. Em WITH_EDITOR, RavenAvailable seleciona SK_Fit12, limpa os morphs e as peças RuaCorte/RuaBarba, monta Rigid12 com a etiqueta RavenHair e sai antes das opções normais. Um novo índice na Rua, por si só, não muda a Raven. Preserva o caminho Rua na ausência de FitLab e o comportamento sem os recursos Rua. Não convertas perfis antigos em variantes nem alteres a identidade narrativa. Se faltar uma base limpa ou uma autorização para mudar a identidade, documenta a limitação e avança apenas no trabalho independente.

## Construir uma opção removível

Inspeciona a origem editável, materiais, UV, pesos e componentes. Identifica o que está gravado na textura final. Para remover uma marca incorporada recupera a base limpa autorizada e recompõe a aparência original por camadas numa cópia. Uma máscara transparente sobre a marca existente não a apaga. Distingue restaurar o original de remover um elemento.

- **Corte e barba** — separa Cut, Hair, Tips, Beard e BeardColor. Usa um componente por peça, reutiliza ou remove o anterior ao trocar e limpa ao mudar de base. Confere o encaixe na cabeça e na mandíbula, com e sem líder de pose. O pivô de Rigid12 pertence àquela peça. Testa orelhas, gola, chapéus, sombras e LOD.
- **Olhos e rosto** — isola a íris da esclera e da córnea. Preserva a assimetria de origem e só cria controlos por lado quando pedidos. Separa Brows, Makeup, Shadow e Lips com máscaras locais. Testa pálpebras e cantos da boca. Evita alterar um material partilhado por várias personagens.
- **Marcas** — usa Mark para cicatrizes e InkFace, InkNeck, InkChest, InkBack, InkRight ou InkLeft para tatuagens. Confere lado anatómico, UV espelhados, costuras e deformação. Separa pigmento, relevo e rugosidade. Compõe sempre da base limpa numa ordem estável e testa a sobreposição com maquilhagem e variações de Skin.

Reutiliza identificadores compatíveis. Não recicles índices guardados nem confundas a ausência de uma opção com a sua cor. Antes de ampliar EField ou limites verifica serialização, validação do servidor, bots, perfis antigos e clientes sem a base. Se um campo não comportar a escolha, desenha a migração e o valor por omissão antes de a expor. Coloca a aplicação da variante no caminho efetivamente usado pela base. Preserva rig, colisões, equipamento e animação.

## Verificar uma mudança de cada vez

A partir da raiz, escolhe um nome de execução único. O auxiliar lê EField atual e cria output/barba-01/appearance.json sem substituir uma ficha anterior.

~~~powershell
$script = '.agents/skills/shadyport-customization/scripts/appearance.py'
python -B $script barba-01 --init Beard
# Preenche before, after e undo com os identificadores observados.
python -B $script barba-01
~~~

Regista cada valor como texto, incluindo índices numéricos. Usa um identificador estável para ausência confirmada. Não inventes medições. O auxiliar compara os três registos completos e exige que só mude o alvo e que desfazer restaure tudo. Não mede píxeis nem confirma suporte do motor. Para duas opções A e B repete a prova de A com B ativa e inativa, depois inverte a ordem. Compara o resultado combinado e remove cada camada separadamente.

Para integração segue Bulk e Desenvolvimento. Mantém catálogo K quando aplicável, inglês e tradução PT-PT, e corre python Tests/languages.py. Usa Tools/RunTest.py para testes Unreal Development no Menu com -ShadyportWardrobe e -RavenShots=<pasta absoluta da execução em output/>. Verifica rosto, troca de base, desfazer, guardar e reabrir. Confirma na TestZone em movimento nos dois ombros, com e sem recursos privados e em dois clientes se afetar rede. Reporta separadamente a ficha, os recursos privados disponíveis, a prova no motor, a aprovação e o que ficou por integrar.
