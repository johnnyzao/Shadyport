# Shadyport · Som de apoio V2

Em revisão no Unreal 5.9, a 14 de dezembro de 2026. O [inventário por pacote](Inventario-Audio.csv) inclui o caminho, a função, a duração dos novos WAV, os ciclos e o SHA-256 de cada pacote. Há 359 pacotes únicos após a integração, incluindo o MetaSound. Os 16 ficheiros anteriores identificados como arquivo continuam disponíveis no catálogo técnico. A partida e os objetos do mostruário usam as versões novas.

| Grupo | Recursos do banco | Comportamento |
| --- | --- | --- |
| Movimento | Step1–4, Slide, Jump, Land | Cadência pela velocidade, sem repetir a tomada anterior. Passos mais baixos em agachamento e suspensos durante o deslize e no ar. A intensidade da aterragem depende da queda. |
| Personagem | Equip, Hurt | Troca e reação a dano independentes de Latch. A Doca 07 usa Equip no modo normal. Os estudos A/B mantêm as tomadas históricas. |
| Frota · [Rebite](../../Assets/Veiculos/Audio/Rebite/README.md) | Engine, Road, Slip | Motor provisório comum, com carga do acelerador replicada. Rolamento e derrapagem seguem a velocidade e o ângulo de deriva, mesmo durante a saída em movimento. Alcance de 32 m. |
| Maré GT · Apoio V2 | GT_Crash, GT_Glass, GT_Wreck | Colisões, vidro do cenário e destruição. Materiais 11 mantém o tratamento separado dos impactos de projéteis. EngineLoop e GT_Skid ficam como fontes anteriores. GT_Landing e GT_Metal não têm gatilho de condução confirmado. |
| Ambiente e objetivos | SFX_Harbour, Siren, Horn | Porto em ciclo, abertura do cofre e sinal do ferry nos modos com esses eventos. |
| Mala | CatchBag, SFX_CaseThrow, SFX_CaseCatch, SFX_CaseBounce | Mostruário, lançamento, receção e ressalto. |
| Interface e treino | SFX_MenuMove, SFX_MenuConfirm, Tap, Ping, Chime | Navegação, confirmação, entrada de MS_Pulse e duas respostas das placas de treino. |

Os passos, o salto e a aterragem são locais. Não introduzem informação sobre a posição dos adversários. A Doca 07 simula passos e deslize. A Baía usa o movimento da personagem. Os 25 efeitos pontuais usam PCM direto. O motor, o porto e a derrapagem usam ciclos. Os WAV somam 3,37 MiB. Este valor mede os ficheiros de origem, não o consumo em execução.

## Produção e validação

As [fontes, créditos e instruções de montagem](../../Assets/Partilhados/Audio/ApoioV2Fontes/README.md) acompanham os [28 WAV](../../Assets/Partilhados/Audio/ApoioV2). A importação usa uma lista fechada de nomes e verifica os PCM reexportados pelo motor, com tolerância de um nível de quantização por amostra. A entrada Tap conserva o caminho original para manter a ligação do MetaSound.

Na raiz do projeto, com UE_ROOT a apontar para o Unreal 5.9, executa em PowerShell. Para importar alterações remove apenas o argumento -ShadyportVerifySupport. A verificação abaixo não grava pacotes.

```powershell
& "$env:UE_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/Shadyport.uproject" -run=pythonscript "-script=$PWD/Tools/Audio/import_apoio.py" -NullRHI -NoSound -NoLiveCoding -unattended -nop4 -ShadyportVerifySupport
python -B Tests/test_apoio_audio.py
```

O ensaio de mistura usa os argumentos -ShadyportInventory -ShadyportAudioProbeSupport e -ShadyportAudioProbe=<pasta isolada em output>. Grava oito segundos da saída principal e termina a sessão de teste. A sequência cobre confirmação, troca, dois passos, deslize, lançamento da mala, colisão, porto e motor. A audição da sequência não cobre a passagem completa do ciclo do porto nem todas as condições de uma partida.
