# Dune · edições de integração (preparadas e aplicadas a 18/12/2026, commit 78c5349)

Aprovado pelo jogador: modelo e materiais, passagem a **automático a 600 rpm**, disparo **Fundição na tomada A**, vazio **Fundição** e recarga **Direto 06**.
Atualizado depois de a Breaker terminar: o patch mínimo é a **linha da Duna (1)**, a **cadência automática (3 e 4)** e a **pega da mão de apoio (6)**. A 2 (tradução) e a 5 (comentário) acompanham estas edições, e a 8 (acessórios) é opcional. Aplica-as **em cima do que a Breaker deixou**. A coluna «antes» é o estado lido às 10:55 e pode ter mudado entretanto. Antes de cada edição, confirma a linha da **Duna**, que é sempre a do índice 4.

## 0. Assets (precisa do Unreal, só na minha vez)

1. `blender -b Assets/Equipamento/Armas/Dune/Dune.blend --python Assets/Equipamento/Armas/Dune/exportar_unreal.py`. Já correu: estão em `Unreal/` os ficheiros `SM_Dune.fbx` (15 141 triângulos), `SM_Dune_Fixed.fbx` (12 547), `SM_Dune_Piece.fbx` (2 594) e `T_Dune_{BaseColor,Normal,RM}.png`.
2. Corre `UnrealEditor-Cmd.exe Shadyport.uproject -run=pythonscript -script=Assets/Equipamento/Armas/Dune/import_dune.py -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics '-ini:Editor:[AudioImporter]:EnableUEWavComp=False'`.
   Cria `/Game/Shadyport/Equipamento/Armas/Dune/` com SM_Dune, SM_Dune_Fixed, SM_Dune_Piece, M_Dune, M_Dune_SteelDark, as três texturas, Estaleiro_Dune_Disparo e Estaleiro_Dune_Vazio.
   Verifica o PCM (±1) de cada som e confirma que o `Polpa_reload4` é o `06-duna.wav` do Direto 06. Espera ver `DUNE_IMPORT PASS`, `DUNE_MESH` com X de −27,1 a 60,9 e `DUNE_PCM` três vezes.
3. O commandlet não pode correr com o jogo aberto a usar o mesmo projeto: fecha só as instâncias que eu abrir.

## 1. `Source/Shadyport/Gameplay/Equipment/ShadyportEstaleiro.h` · linha da Duna em `Designs[]`

Antes:
```cpp
        {TEXT("Duna"),TEXT("Dune"),TEXT("Olive green"),TEXT("ochre"),1.16f,.21f,21,{18,0,4},{-10,-4.2,5}},
```
Depois. A 18/12/2026, o jogador autorizou nesta sessão que a linha da Dune use os campos `Mesh`, `Shot` e `Dry` para apontar para os ficheiros dela. Não copia nada do que a Breaker afinou, e o Rig e o Character não mudam:
```cpp
        // Dune: the pivot is on the grip axis; one centimetre forward keeps the hand off the magazine.
        {TEXT("Duna"),TEXT("Dune"),TEXT("Wood and steel"),TEXT("ochre"),1.16f,.21f,21,{1,0,0},{7,-4.2,9},
            TEXT("/Game/Shadyport/Equipamento/Armas/Dune/SM_Dune"),
            TEXT("/Game/Shadyport/Equipamento/Armas/Dune/Estaleiro_Dune_Disparo"),1.f,
            TEXT("/Game/Shadyport/Equipamento/Armas/Dune/Estaleiro_Dune_Vazio")},
```
- **Centre {1,0,0}:** sai do ensaio anatómico (ver `HANDOFF.md`). O `ModelGrip` põe a origem da malha em socket + R·Centre.
- **Tag {7,−4.2,9}:** o amuleto fica no mesmo sítio em relação à mão que na Duna, porque Centre + Tag antigos (8, −4,2, 9) menos o novo Centre dá este valor. Fica 2 cm ao lado da caixa. Confirma no Pátio.
- **ShotGain 1, ou seja, o valor por defeito:** não copio o +3 dB da Breaker, porque o jogador disse que as regras dela não passam para as outras armas sem ele as passar. O material também não tem remapeamento: o M_Dune liga o roughness e o metálico das texturas aprovadas diretamente, sem os Lerp/parâmetros do M_Breaker.
- **Dry:** toca o vazio Fundição que o jogador aprovou para a Dune. Os assets antigos da Duna (SM_Duna, Recarga/SM_Duna_*, Lambda*_shot4_*) ficam intactos.
- `ReloadPath()` passa a dar `.../Dune/SM_Dune_Fixed` e `_Piece`, que o `import_dune.py` cria ao lado da malha, como na Breaker.

## 2. `Source/Shadyport/Core/ShadyportPortuguese.inl` · acabamento novo

Acrescenta, junto das outras cores das armas (perto de `{TEXT("Olive green"),...}`):
```cpp
{TEXT("Wood and steel"),TEXT("Madeira e aço")},
```
Deixa `Olive green` ficar só se outro sítio o usar: hoje só a Duna o usa. Se o `python Tests/idiomas.py` se queixar de entradas sem uso, retira-a. Corre esse teste no fim.

## 3. `Source/Shadyport/Gameplay/Equipment/ShadyportCadence.h` · cadência

Antes:
```cpp
    inline constexpr double VagaInterval=.146, NorteInterval=.070;
```
Depois:
```cpp
    inline constexpr double VagaInterval=.146, NorteInterval=.070, DunaInterval=.100; // Dune: automatic at 600 rpm
```

## 4. `Source/Shadyport/Gameplay/Equipment/ShadyportFpsRules.h` · de rajada para automático

Antes:
```cpp
        {ETrigger::Burst,.58,1,.015},   {ETrigger::Repeat,NorteInterval,1,.036},
```
Depois:
```cpp
        {ETrigger::Repeat,DunaInterval,1,.015}, {ETrigger::Repeat,NorteInterval,1,.036},
```
- O drift de .015 mantém a precisão em movimento que a Duna já tinha. `ETrigger::Burst` e `BurstInterval` ficam no código (o `Character.cpp` usa-os de forma genérica), mas deixam de ter utilizador.
- **Equilíbrio, a decidir pelo Design de jogo:** com o dano de hoje (`{35,28,24,21}` em `ShadyportRules.h`), a cadência passa de cerca de 3,8 para 10 tiros por segundo, ou seja 2,6 vezes o DPS. Fica 46 % acima da Breaker (35 a cada 0,146 s). O jogador aprovou os 600 rpm, mas não reviu o dano. Mantive o dano e assinalo o risco.

## 5. `Source/Shadyport/Gameplay/ShadyportRules.h` · só o comentário

Antes: `{{35,28,24,21},100,200,.83},    // Duna · burst rifle`
Depois: `{{35,28,24,21},100,200,.83},    // Duna · automatic rifle (Dune, 600 rpm)`

## 6. `Source/Shadyport/Visuals/Characters/ShadyportViewArms.cpp` · pega da mão de apoio

Antes (com o valor da Breaker de agora):
```cpp
        static const FSupportGrip Grips[]={{33.3,20.,10.,0.,10.9,3.6,3.55,30.}};
        if (Design<0 || Design>=UE_ARRAY_COUNT(Grips)) return false;
```
Depois (a entrada da Breaker fica como ela a deixar; os índices 1 a 3 ficam vazios e não têm pega):
```cpp
        // Breaker and Dune hold the handguard; an empty entry (A=0) leaves the support hand free.
        static const FSupportGrip Grips[]={{33.3,20.,10.,0.,10.9,3.6,3.55,30.},{},{},{},
            {31.,20.,10.,0.,5.52,3.01,1.98,30.}};
        if (Design<0 || Design>=UE_ARRAY_COUNT(Grips) || Grips[Design].A<=0) return false;
```
- O guarda-mão da Dune vai de X 23,3 a 38,7. A secção em X 31 tem centro (0, 5,52) e meias medidas de 3,01 × 1,98 cm, no espaço da malha com a origem no pivot do punho.
- Yaw, Roll e Swing são os da Breaker. Afina-os ao vivo com `-SupportGrip="31 20 10 0 5.52 3.01 1.98 30"`.
- É uma mudança visível: a Duna não tinha mão de apoio. Se ficar mal no Pátio, a entrada 4 sai e a mão esquerda fica livre, como antes.

## 7. `ShadyportReloadBake.cpp` · não muda

As peças `_Fixed` e `_Piece` entram já separadas ao lado da malha, por isso o bake não as usa. A entrada antiga `{-5.,5.,-16.,-2.9,17.}` fica como está.

## 8. (Opcional, recomendado) `Source/Shadyport/Visuals/Characters/ShadyportAccessories.cpp` · layout dos acessórios do modelo 4

Não é uma pega. Sem esta edição, as peças de estilo e o ponto de saída da `Muzzle()` ficam nas medidas da malha antiga: o `TipZ` dá a altura do clarão e da origem do tiro. Aplica-a só se a orquestradora quiser o patch mínimo com esta exceção. Se não, fica como pendência.

Antes: `{-11,0,-12,5.6,.41,4.5}` (a quinta entrada de `Layout[]`)
Depois: `{6,18.3,-7.1,6.1,.41,1.8}`
- **Crown 6:** a mira fica por cima da tampa da caixa, que tem o topo a Z 11,0 entre X 0 e 15 cm (o mesmo sítio que o −11 dava a partir do centro antigo).
- **Recess 1.8:** o topo da bbox (12,84, na alça) menos a tampa da caixa (11,0), para a mira assentar na tampa.
- **BaseX/BaseZ 18.3/−7.1:** centro do carregador curvo, para o «Double Stow».
- **TipZ 6.1:** altura do eixo do cano na boca, medida no Blender (Z 5,1 a 7,2 para X acima de 60,2). A `Muzzle()` usa-a para o clarão e para a origem do tiro.
- O `DetailScale` do modelo 4 (.55, .53, .53) fica como está. Valida cada acessório no Pátio.

## 9. `ShadyportViewHandling.h` e `ShadyportReloadView.cpp`

Não mudam. O perfil `{.1,1.1,4.2,8,12,2.3,4.4}` mantém-se: a arma tem quase o mesmo comprimento (−4 cm) e o mesmo peso visual. A recarga não tem casos especiais para o design 4. O sacar fica igual.

## 10. Compilação e validação (na minha vez)

- Live Coding numa janela já aberta (`LiveCoding.Compile`). Se não aceitar (a mudança de `constexpr` nas tabelas pode ser estrutural), usa o `Build.bat`.
- No Pátio, com `Tools/Shadyport.ps1 Live -Patio`, verifica:
  - o sacar igual;
  - a pega na primeira e na terceira pessoa, incluindo o antebraço na coronha e a mão esquerda no guarda-mão;
  - o modo automático a 600 rpm, com o som da tomada A com Fundição;
  - a recarga com o Direto 06 e o carregador a sair e a encaixar;
  - os acessórios;
  - o menu K (a Dune aparece no slot da Duna e gera-se);
  - o `python Tests/idiomas.py`.
- Fecha as instâncias que eu abrir. Não faço commits.
