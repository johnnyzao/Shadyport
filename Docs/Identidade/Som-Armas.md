# Shadyport · Identidade sonora das armas

**Direto 06 · Aprovado em 13 de dezembro de 2026.** A partida usa os nove WAV de [Direto 06](SomArmas/FUGA-Recargas-Direto.zip) nas recargas do Estaleiro. Estes ficheiros são a referência obrigatória para o som das armas. Antes de criar, rever ou integrar áudio, ouve os originais e consulta a [seleção completa](SomArmas/FUGA-Recargas-Selecao.zip).

## O que preservar

1. **Proximidade e peso.** O contacto soa perto do jogador. Usa gravações de objetos com um ataque claro, corpo curto e uma cauda natural que se apaga antes do gesto seguinte. A textura húmida de Polpa dá peso pontual ao toque. Ouve a Vaga.
2. **Silêncio entre gestos.** Cada som tem de corresponder a um movimento visível. Mantém o espaço entre contactos. Evita atrito contínuo de luva ou tecido, roquetes a correr, raspagens e cliques sem gesto. Ouve a Salina e a pausa longa da Falésia.
3. **O mesmo material nos dois sentidos.** A saída e o encaixe têm de parecer duas ações do mesmo objeto. Varia a ordem e a força dos toques, mantendo o corpo, a ressonância e a duração da cauda. Na Duna, o encaixe aprovado é o da revisão 04. A revisão 06 preserva-o amostra por amostra e dá à saída a mesma cor, com um toque secundário mais leve 16 ms depois do principal.
4. **Agudos controlados.** O clique tem de se distinguir sem sobressair como um tinido. Se um toque ficar estridente, isola a gravação responsável e corrige esse contacto. Na Vaga e na Duna, o fecho de caixa substituiu o clique agudo. Conserva os ataques e a dinâmica dos restantes gestos.
5. **Ritmo e fidelidade.** Para os nove sons existentes, importa o WAV original completo, em PCM de 16 bits, mono, a 48 kHz. Conserva o número de amostras, os silêncios e a cauda. Usa tom e ganho unitários no recurso e deixa o volume de reprodução a cargo da mistura do jogo. Preserva a dinâmica de origem e a reprodução a 1×. A igualação de volume da galeria serve apenas para comparar propostas.

Para sons novos, ouve o gesto equivalente do banco antes de escolher as tomadas. Compara os dois sons isolados ao mesmo volume percebido e depois no ritmo da animação. Confirma o resultado no Unreal em primeira e terceira pessoa. Verifica sobretudo se os contactos estão sincronizados, se a passagem entre gestos fica limpa e se a repetição cansa o ouvido. Uma nova interpretação só substitui a referência após aprovação do jogador.

## Os nove ficheiros da partida

As marcas indicam os fotogramas de contacto da captura da Doca 07 a 24 fotogramas por segundo, numerados desde zero. A montagem está quantizada a 48 kHz, com 2 000 amostras por fotograma. Os picos das gravações podem ficar alguns milissegundos de cada lado da marca. A duração inclui a folga final de 140 ms.

| Ficheiro no ZIP | Modelo e gesto | Marcas | Duração | Amostras |
| --- | --- | --- | ---: | ---: |
| `01-vaga.wav` | Vaga | 6, 20 | 1,29 s | 61 920 |
| `02-brasa.wav` | Brasa | 5, 16 | 1,06 s | 50 880 |
| `03-salina.wav` | Salina · ciclo | 4, 9 | 0,69 s | 33 120 |
| `04-salina-vazio.wav` | Salina · entrada a vazio | 1, 4, 9 | 0,69 s | 33 120 |
| `05-falesia.wav` | Falésia | 8, 25, 29, 33 | 1,63 s | 78 240 |
| `06-duna.wav` | Duna | 7, 23 | 1,47 s | 70 560 |
| `07-norte.wav` | Norte | 4, 14 | 0,95 s | 45 600 |
| `08-basalto.wav` | Basalto · ciclo | 6, 11 | 0,87 s | 41 760 |
| `09-basalto-vazio.wav` | Basalto · entrada a vazio | 1, 6, 11 | 0,87 s | 41 760 |

Na Salina e no Basalto, a entrada a vazio tem um toque inicial próprio. Usa o ficheiro correspondente ao estado do jogo. A audição original partilhou a mesma captura de imagem entre as duas versões de cada modelo.

### Importar e verificar no Unreal

O [importador das recargas](../../Assets/Armas/Estaleiro/Audio/Lambda/import_polpa.py) usa o ZIP de Direto 06 e valida os nove nomes e os respetivos SHA-256. Os nomes internos `Polpa_reload*` mantêm as ligações da partida e da Doca 07 aos recursos existentes.

Na raiz do Shadyport, com `UE_ROOT` definido para a instalação do Unreal 5.9, o comando seguinte **só verifica** os recursos instalados. Reabre cada SoundWave, compara as amostras exportadas com o PCM original, verifica o carregamento direto em memória e confirma o tom e o volume do recurso a 1. O exportador do Unreal 5.9 passa por ponto flutuante, pelo que a comparação de exportação admite um passo de quantização de 16 bits.

```powershell
$script = (Resolve-Path 'Assets/Armas/Estaleiro/Audio/Lambda/import_polpa.py').Path
& "$env:UE_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/Shadyport.uproject" -run=pythonscript "-script=$script" -NullRHI -unattended -NoSound -NoLiveCoding -ShadyportVerifyWeaponAudio
```

Para repor as nove recargas, executa o mesmo comando sem `-ShadyportVerifyWeaponAudio` e acrescenta `'-ini:Editor:[AudioImporter]:EnableUEWavComp=False'`. Este parâmetro guarda o WAV de origem no recurso sem a transformação interna do editor e permite comparar o seu conteúdo com o WAV do ZIP. Volta a verificar numa segunda execução com `-ShadyportVerifyWeaponAudio`. O resultado esperado é `SHADYPORT_DIRETO_PCM PASS 9 verify_only=True`. A conferência das amostras complementa a audição em partida.

## Seleção de identidade

O [arquivo de comparação](SomArmas/FUGA-Recargas-Selecao.zip) guarda as outras quatro propostas e a versão anterior. Cada pasta contém os mesmos nove nomes da tabela. Para uma comparação direta, ouve o mesmo ficheiro em cada pasta. **Só Direto 06 está aprovado para as recargas em partida.**

| Mistura | O que se ouve |
| --- | --- |
| Direto 06 | Contacto próximo, com pouco prolongamento e pausas nítidas. É o padrão de produção. |
| Cinema | Mais peso grave e uma breve reflexão de sala. |
| Polpa | Compressão húmida em primeiro plano e uma cauda abafada. |
| Trinco | Roquete e cliques mais destacados. |
| Camurça | Tecido em primeiro plano e um fecho amortecido. |
| Anterior | A recarga que precedeu a seleção, guardada à parte das cinco propostas. |

Os disparos e os contactos com parede, metal, madeira e vidro conservam **Estalo**. Para os impactos de cabeça e corpo, a escolha é **Polpa** de [Impactos 02](Impactos02/index.html#vaga). Essa aprovação aplica-se aos impactos. O arquivo de recargas tem também uma interpretação chamada Polpa, guardada para comparação. Consulta as [fontes de Lambda](../../Assets/Armas/Estaleiro/Audio/Lambda/README.md) e os [créditos dos impactos](Impactos02/creditos.txt).

## Conferência e reprodução

- [Direto 06 · SHA-256 por WAV](SomArmas/Direto-06.sha256) contém a soma do ficheiro completo, incluindo o cabeçalho. O ZIP aprovado tem SHA-256 `d250e931fffa20016a1a74a7ada6a8d493997119cc4955b80c17b7d19a126781`. Para conferir uma importação que reescreva o cabeçalho, compara os dados PCM e o formato com o WAV extraído.
- [Seleção · 45 WAV](SomArmas/FUGA-Recargas-Selecao.zip) inclui `Selecao.sha256`, os créditos e os parâmetros de geração. As amostras são as da audição original, sem igualação de volume gravada.
- [Fontes e montagem](SomArmas/Fontes.zip) preserva as gravações, os cinco originais de foley gerados localmente, as receitas, os scripts e as dependências do projeto usadas na montagem. [Créditos e licenças](SomArmas/creditos.txt) documentam a fase de estudo. A aprovação posterior de Direto 06 está registada nesta página.

A produção combinou fivela, roquete, tecido, objetos e fruta com tomadas locais de Stable Audio 3 Small-SFX Base na RTX 3060 Ti. As descrições, as sementes e a revisão do modelo estão em `FoleyCUDA/generation.json`. Para reproduzir a seleção, usa os WAV já arquivados em `FoleyCUDA/`. A montagem dispensa a placa gráfica e uma nova geração.

1. Extrai `Fontes.zip` para uma pasta isolada dentro de `output/` na raiz do Shadyport. Trabalha na pasta extraída, junto de `LEIA-ME.txt`.
2. Usa Python com NumPy, SciPy, PyAV e pyloudnorm. A reprodução foi verificada com Python 3.13.15, NumPy 2.4.4, SciPy 1.18.1, PyAV 17.1.0 e pyloudnorm 0.2.0.
3. Executa `python -B Assets/Armas/Estaleiro/Audio/Lambda/recargas_preview.py --out output/recargas`. Os cinco ZIP e o banco de audição ficam em `output/recargas/` dentro da cópia. O banco também contém a versão Anterior.
4. Confere os SHA-256 dos WAV com os manifestos. O banco original `banco.js` do Direto 06 em Windows tem SHA-256 `25bbd9fb52196bf595e1087780cd91e4d5ddde227a7e2a35fe38ca28d1048472`. Os ZIP reconstruídos podem ter datas internas diferentes. Preserva o arquivo aprovado e limpa os temporários da verificação.
