# Fecho das portas laterais

Em 18 de dezembro de 2026, o jogador escolheu o Direto 01 para o Maré GT, Bica, Vértice, Regente, Cais e Trovão. O som toca uma vez no contacto da porta com a carroçaria, na entrada e na saída. O jogador aprovou a integração no Unreal com abertura de 30°. O jogo reproduz o Direto 01 em áudio espacial no fecho.

- `Direto01.wav` é o ficheiro aprovado na preview, PCM 16 bits mono a 48 kHz, com o ataque alinhado pelo contacto.
- `ElevenLabs-01.wav` conserva a primeira tomada original em estéreo. [Geração no ElevenLabs Sound Effects v3](https://elevenlabs.io/app/sound-effects/history?id=HEPujNcepDQ2aP7XSdcY), duração pedida de 0,5 s, influência de 30%, sem repetição.
- SHA-256 do ficheiro aprovado `7085ccd8cb201ea1626084156ed963969248b8b60fae9253e361868784062ed0`.

O jogo carrega o PCM de `Content/Shadyport/Frota/door-direto01.pcm`. O ensaio `Shadyport.TestSideDoors` na TestZone verifica os seis modelos de garagem e a reposição da carroçaria após fechar. O GT de estúdio e o Lambo mantêm o comportamento próprio.

## Pedido original

One modern car side door shutting firmly, exterior close microphone. Immediate solid low thump of the rubber seal and a distinct short mechanical latch clack together, brief natural body resonance fading to silence. Dry isolated realistic automotive Foley, no engine, no ambience, no music.
