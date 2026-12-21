# Estaleiro 07 · estudos sonoros A e B

**Em revisão no Unreal.** Foram importados 40 efeitos para a Doca 07. A escolha artística continua pendente. MK4A e R880 são identificadores fictícios. A seleção de sons não determina as classes de jogo.

## Proveniência e direitos de distribuição

| Gravação | Autor e origem | Licença e atribuição | Utilização |
| --- | --- | --- | --- |
| [The Free Firearm Sound Library · Prepared SFX Library](https://opengameart.org/content/the-free-firearm-sound-library) | Ben Jaszczak, Brian Nelson, Kevin Heras e Matthew Nanney | [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/). Créditos opcionais. | Doze tomadas de campo para as ações, com origem identificada no [registo por ficheiro](measurement.csv). |
| [Tools Ratchet](https://commons.wikimedia.org/wiki/File:Tools_Ratchet.ogg) | CapsLok, via Freesound | CC0 1.0. Créditos opcionais. | Gravação de uma ferramenta de roquete numa garagem. |
| [Buckling on seatbelt clattering](https://commons.wikimedia.org/wiki/File:Buckling_on_seatbelt_clattering.ogg) | natalie, PDSounds.org | Dedicação ao domínio público pela autora. Créditos opcionais. | Gravação de uma fivela de cinto. |

As três fontes permitem cópia, edição e redistribuição, incluindo a incorporação em jogos comerciais, sem pagamento ou atribuição obrigatória. Guardámos os créditos, os originais utilizados e a folha de identificação da biblioteca em [Sources](Sources). Não há material extraído de jogos ou vídeos.

## Ouvir na Doca 07

Seleciona **1** ou **3**. **F8** percorre a referência sintetizada, A e B. **L** permite ouvir uma ação isolada. **F7** repete a sequência de troca, mira, ação e recarga. Compara primeiro no mesmo ambiente e com a mesma perspetiva.

- **A** usa três tomadas por modelo. O roquete acompanha a recarga e a fivela assinala a troca.
- **B** usa três outras tomadas por modelo. A fivela acompanha a recarga e o roquete assinala a troca.
- **F9** alterna entre reflexões curtas filtradas de interior e a cauda original de exterior. São dois tratamentos das gravações. A sala de treino mantém a mesma geometria e não existe uma faixa contínua de ambiente.
- **F10** alterna entre reprodução local e uma fonte simulada à distância. O teste em rede da Baía conserva os sons existentes.

As sete referências originais continuam disponíveis. As propostas só passam aos restantes modelos depois da escolha do jogador.

## Preparação e níveis

Em [Exports](Exports) há 24 ações, oito recargas e oito trocas. Os WAV são estéreo PCM de 16 bits a 48 kHz. A duração é de 1,25 s para ação, 0,55 s para recarga e 0,28 s para troca. O gerador verifica a presença de um ataque dominante, aplica fades curtos e evita cortes duros.

As 24 ações partem de −23,50 LUFS em janelas de 1,25 s. Doze tomadas precisaram de limitação suave de pico. Os picos dos ficheiros ficaram entre −4,43 e −1,11 dBFS. A referência sintetizada foi medida com silêncio a completar a janela.

O que interessa para a comparação é o nível de reprodução. Na primeira passagem, a MK4A B de exterior diferia 2,93 LU da A. Parte da cauda ficava abaixo do limiar de medição BS.1770 depois da mistura. Verifiquei a forma de onda contra o original e ajustei o decaimento entre 55 e 650 ms em cinco tomadas da MK4A, com uma subida gradual de 0,5 a 2 dB. Mantive o ataque e o ganho de reprodução comuns. A simulação do ganho local de 0,38 prevê entre −31,93 e −31,85 LUFS. Antes do ganho, a diferença máxima para o alvo inicial é agora 1,71 LU. O manifesto distingue esses dois níveis. A prova de jogo usa a saída do Unreal, incluindo o processamento do motor.

O [manifesto](measurement.csv) regista origem, posição do ataque, tratamento, nível e pico de cada saída. Para regenerar usa `python -B Tools/shipyard_audio_studies.py` com PyAV, NumPy e pyloudnorm. O Python do Unreal executa `Tools/import_shipyard_studies.py` para criar os recursos SoundWave em `/Game/Shadyport/Audio`. Os nomes seguem `Estaleiro_<A|B>_<MK4A|R880>_<In|Out>_<Shot1|Shot2|Shot3|Reload|Equip>`.
