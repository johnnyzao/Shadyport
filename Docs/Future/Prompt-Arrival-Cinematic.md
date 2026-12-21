# Prompt · Cinemática inicial: a chegada à cidade

Cola numa sessão nova, na raiz do Shadyport, tudo o que está abaixo da linha.

---

Muda a primeira entrada no Shadyport. Hoje o jogador cai numa esquadra, escreve o nome numa placa e já é um criminoso. Passa a ser assim:

1. **Cria a personagem.** É a primeira coisa que vê.
2. **Vê essa personagem na cinemática.** Um corpo fictício da cena recebe a aparência que ele acabou de criar.
3. **Entra no mundo.**

A cinemática conta a chegada de uma pessoa à cidade: avião, aeroporto, passaporte, fotografia para o bilhete de identidade e saída para a rua. É alguém que chega, não um bandido. Tem a mesma força da cena da prisão, mas sem prisão. Quero uma coisa fora da caixa, com realização a sério, e não uma sequência de planos parados.

Segue o `AGENTS.md`. Usa as skills que já temos, quando servirem: `cinema` para planos, luz e ritmo, `clay-graph-animation` para gestos e mãos, `gaming-motion` para impactos e transições, `shadyport-ui` (em `.agents/skills/`) para a interface e `game-playtest` para testar o percurso. Lê cada uma antes da fase em que a usas.

## O que existe hoje

Confirma no código antes de mexer:

- `Source/Shadyport/UI/ShadyportBooking.h/.cpp` é a cinemática atual. Toca um filme já renderizado, `Content/Movies/Ficha.mp4`, e por isso **não pode receber a personagem do jogador**. A nova tem de ser em 3D, em tempo real no Unreal.
- O nome fica em `Saved/Ficha.ini` e lê-se com `StoredName()`, usado em `ShadyportGuild.cpp` e `ShadyportGuildPage.cpp`. A regra é de 3 a 10 caracteres: letras, números, `_` ou `-`.
- `AShadyportGallery::SwitchView` decide se corre a Ficha e `StartOpening()` abre o Tambor. `ShadyportGalleryUI.cpp` encaminha a pintura, as teclas e o rato.
- O editor da personagem é o Vestuário: `OpenWardrobe()`, em `ShadyportGalleryInspect.cpp`, e `ShadyportGalleryStreet.cpp`. Grava em `Saved/Rua.ini`.
- `ShadyportStreet::Wear(Corpo, Look)` veste a aparência do jogador sobre o esqueleto `SK_Ladrao`. É assim que o corpo da cena a recebe.
- A mala Duffel (`ShadyportWearPack`) pode servir de bagagem. `UShadyportDuffelPart::Dress` só precisa do corpo.
- As personagens não têm ossos nem morphs de expressão facial. Não conseguem sorrir: o final vive do gesto, da cabeça e do olhar.
- O lobby ainda não existe.

## Percurso do jogador

- **Primeira entrada:** abre logo a criação da personagem, com o Vestuário que já temos. Sem «Back», o Esc não sai e o botão passa a «Continue». Ao continuar, grava a aparência e começa a cinemática.
- **Nome:** escreve-se durante a cinemática, dentro do próprio passaporte.
- **Fim:** passa para o menu por uma única função, para mais tarde abrir o lobby. O lobby não aparece na cinemática.
- **Perfis antigos:** quem já passou pela primeira entrada não repete nada e mantém o nome.
- **Esc:** antes da assinatura salta para o nome, que é obrigatório. Depois da assinatura termina a cinemática.
- **Ficha:** deixa de correr na primeira entrada. Guarda o código e os ficheiros, acessíveis com `-ShadyportFicha`.
- **Testes existentes:** os que usam `-NoShadyportFicha` também têm de saltar a criação e a chegada.

## Guião de partida

Cerca de 30 segundos, mais o tempo que o jogador demorar a escrever. Melhora-o à vontade, desde que mantenhas a ordem e os momentos.

| Tempo | Momento | O que se vê |
| --- | --- | --- |
| 0–6 s | Aterragem | Fim de tarde. O avião toca na pista, sai fumo dos pneus e a cidade aparece ao fundo. |
| 6–10 s | Aeroporto | Corte para os pés e a mala, depois a personagem de frente, a andar para o controlo. |
| 10–14 s | Balcão | Entrega o passaporte ao agente. Trocam um olhar e uma frase curta. |
| 14–18 s | Passaporte | Grande plano da página. A cena espera enquanto o jogador escreve e cada letra aparece no papel. Assina, o carimbo cai e a tinta fica. |
| 18–22 s | Fotografia | Cabina vista pela mira da câmara, com contagem e flash. |
| 22–25 s | Bilhete de identidade | Sai da impressora com a fotografia e o nome do jogador. |
| 25–30 s | Cidade | As portas abrem, a luz entra e a personagem sai. A câmara aproxima-se da cara e ela faz o gesto final. |

Três coisas não podem ser a fingir:

- **O nome** fica mesmo escrito no passaporte e no bilhete, e guardado no perfil.
- **A fotografia** é tirada à personagem do jogador, na cabina, naquele instante.
- **A personagem** é a que ele criou em todos os planos: corpo, cara, cabelo, barba, marcas e tatuagens.

**Gesto final:** gostei muito do zoom na cara do bandido e quero manter essa ideia, sem cara de mau. A minha sugestão é dois dedos à testa, em continência descontraída para a câmara, com um aceno de cabeça. Propõe outro se for melhor.

## Realização

- **Câmara:** cada plano tem uma razão e um movimento. Usa profundidade de campo nos planos próximos e cortes ligados pela ação, como o carimbo ou o flash.
- **Corpo:** andar e parar partem do mocap do GASP. `Content/Shadyport/Motion/LocomocaoGASP.bin` já tem o repouso e o andar. Os gestos das mãos entram por cima e cumprem as amplitudes do `AGENTS.md`.
- **Contactos:** a mão segura mesmo o passaporte e o agente segura mesmo o carimbo. Nada flutua nem atravessa.
- **Luz:** a exposição automática está desligada e não há Lumen. Os interiores precisam de luzes próprias. Repõe o sol do menu no fim.
- **Interface:** Sal & Cobalto e as letras da casa. O título Shadyport fica sozinho, sem slogans. Textos em inglês no código, com tradução em `ShadyportPortuguese.inl`.
- **Nome da cidade:** usa «Bahia» nos letreiros e documentos.
- **Som:** começa pelos sons do projeto. Não gastes créditos no ElevenLabs nem no Tripo sem eu autorizar.

## Material já começado

Outra sessão deixou uma base. Podes usá-la, corrigi-la ou deitá-la fora:

- **Modelos provisórios feitos no Blender:** avião, pista com cidade, sala de chegadas, cabina, passaporte, carimbo, bilhete, impressora e saída. As malhas estão em `Assets/Interface/Arrival/` e o importado em `Content/Shadyport/Art/Chegada/`. Geram-se com `Tools/Arrival/models.py` e importam-se com `Tools/Arrival/import_arrival.py`. Ainda ninguém os viu com luz no Unreal.
- **Rascunho de C++:** está em `output/chegada-1219/rascunho/`, com um corpo que mistura o GASP com gestos do braço direito. Está incompleto e nunca foi compilado.
- **Medidas do esqueleto:** `output/chegada-1219/medidas.json`.

## Coordenação

`Docs/Future/Prompt-Lobby-Shop-BlackMarket.md` descreve um enxame de sessões que pode estar a correr. A cinemática inicial está fora dele e é a versão A. A frente D6 faz uma versão B só para comparar: não lhe mexas. Confirma quem está ativo e avisa que ficas com `ShadyportFicha.*`, `ShadyportGallery.*`, `ShadyportGalleryUI.cpp`, `ShadyportGalleryStreet.cpp` e os ficheiros novos da chegada. A escolha da máscara no editor pertence à frente B3. O enxame já reserva estes ficheiros para a sessão da cinemática. As mudanças de que B3 e C2 precisem neles ficam em `output/enxame-1219/cinematica/` e só se aplicam depois de eu dizer que a cinemática acabou. As traduções em `ShadyportPortuguese.inl` combinam-se com a frente D4.

## Como avançar

1. **Guião em imagens.** Monta os planos no Unreal, com luz e câmara, e mostra-me uma captura de cada um com a personagem. Diz o que mudarias no guião e **pára aqui** até eu aprovar.
2. **Cinemática completa.** Faz o movimento, o passaporte, a fotografia, o bilhete, o som e a ligação à criação da personagem.
3. **Afinação.** Vê-a do princípio ao fim no jogo, corrige o que estiver mal e abre-a para eu a ver.

## Está pronto quando

- Um perfil novo passa pela criação, pela cinemática e pelo menu, sem ecrãs mortos nem saltos.
- Testaste homem e mulher, corpos Lean e Slim e aparências muito diferentes. A cara fica sempre bem enquadrada e as mãos no sítio.
- Testaste nomes de 3 e de 10 caracteres, nomes inválidos, apagar letras e Esc antes e depois da assinatura.
- O nome e a fotografia aparecem certos no passaporte e no bilhete, e o nome continua lá depois de reiniciar.
- Um perfil antigo entra direto no menu, com o nome intacto.
- Viste todos os planos no Unreal, em 16:9 e em ultrawide, em inglês e em português.
- `python Tests/languages.py` passa e atualizaste `Docs/Identity/Entry.md`.

No fim, diz-me como voltar a ver a cinemática sem apagar o meu perfil, o que testaste, o que ficou provisório e que modelos ou sons valeria a pena refazer com créditos. Não faças commit sem eu pedir.
