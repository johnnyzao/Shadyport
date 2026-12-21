# KA47 · edições de integração (preparadas e aplicadas a 18/12/2026, commit 78c5349)

Aprovado pelo jogador: modelo e materiais, passagem a **automático a 600 rpm**, disparo **Fundição na tomada A**, vazio **Fundição** e recarga **Direto 06**.
Atualizado depois de a MK4A terminar: o patch mínimo é a **linha da KA47 (1)**, a **cadência automática (3 e 4)** e a **pega da mão de apoio (6)**. A 2 (tradução) e a 5 (comentário) acompanham estas edições, e a 8 (acessórios) é opcional. Aplica-as **em cima do que a MK4A deixou**. A coluna «antes» é o estado lido às 10:55 e pode ter mudado entretanto. Antes de cada edição, confirma a linha da **KA47**, que é sempre a do índice 4.

## 0. Assets (precisa do Unreal, só na minha vez)

1. `blender -b Assets/Equipment/Weapons/KA47/KA47.blend --python Assets/Equipment/Weapons/KA47/export_unreal.py`. Já correu: estão em `Unreal/` os ficheiros `SM_KA47.fbx` (15 141 triângulos), `SM_KA47_Fixed.fbx` (12 547), `SM_KA47_Piece.fbx` (2 594) e `T_KA47_{BaseColor,Normal,RM}.png`.
2. Corre `UnrealEditor-Cmd.exe Shadyport.uproject -run=pythonscript -script=Assets/Equipment/Weapons/KA47/import_KA47.py -NullRHI -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics '-ini:Editor:[AudioImporter]:EnableUEWavComp=False'`.
   Cria `/Game/Shadyport/Equipamento/Armas/KA47/` com SM_KA47, SM_KA47_Fixed, SM_KA47_Piece, M_KA47, M_KA47_SteelDark, as três texturas, Estaleiro_KA47_Disparo e Estaleiro_KA47_Vazio.
   Verifica o PCM (±1) de cada som e confirma que o `Polpa_reload4` é o `06-KA47.wav` do Direto 06. Espera ver `KA47_IMPORT PASS`, `KA47_MESH` com X de −27,1 a 60,9 e `KA47_PCM` três vezes.
3. O commandlet não pode correr com o jogo aberto a usar o mesmo projeto: fecha só as instâncias que eu abrir.

## 1. `Source/Shadyport/Gameplay/Equipment/ShadyportShipyard.h` · linha da KA47 em `Designs[]`

Antes:
```cpp
        {TEXT("KA47"),TEXT("KA47"),TEXT("Olive green"),TEXT("ochre"),1.16f,.21f,21,{18,0,4},{-10,-4.2,5}},
```
Depois. A 18/12/2026, o jogador autorizou nesta sessão que a linha da KA47 use os campos `Mesh`, `Shot` e `Dry` para apontar para os ficheiros dela. Não copia nada do que a MK4A afinou, e o Rig e o Character não mudam:
```cpp
        // KA47: the pivot is on the grip axis; one centimetre forward keeps the hand off the magazine.
        {TEXT("KA47"),TEXT("KA47"),TEXT("Wood and steel"),TEXT("ochre"),1.16f,.21f,21,{1,0,0},{7,-4.2,9},
            TEXT("/Game/Shadyport/Equipamento/Armas/KA47/SM_KA47"),
            TEXT("/Game/Shadyport/Equipamento/Armas/KA47/Estaleiro_KA47_Disparo"),1.f,
            TEXT("/Game/Shadyport/Equipamento/Armas/KA47/Estaleiro_KA47_Vazio")},
```
- **Centre {1,0,0}:** sai do ensaio anatómico (ver `HANDOFF.md`). O `ModelGrip` põe a origem da malha em socket + R·Centre.
- **Tag {7,−4.2,9}:** o amuleto fica no mesmo sítio em relação à mão que na KA47, porque Centre + Tag antigos (8, −4,2, 9) menos o novo Centre dá este valor. Fica 2 cm ao lado da caixa. Confirma na TestZone.
- **ShotGain 1, ou seja, o valor por defeito:** não copio o +3 dB da MK4A, porque o jogador disse que as regras dela não passam para as outras armas sem ele as passar. O material também não tem remapeamento: o M_KA47 liga o roughness e o metálico das texturas aprovadas diretamente, sem os Lerp/parâmetros do M_MK4A.
- **Dry:** toca o vazio Fundição que o jogador aprovou para a KA47. Os assets antigos da KA47 (SM_KA47, Recarga/SM_KA47_*, Lambda*_shot4_*) ficam intactos.
- `ReloadPath()` passa a dar `.../KA47/SM_KA47_Fixed` e `_Piece`, que o `import_KA47.py` cria ao lado da malha, como na MK4A.

## 2. `Source/Shadyport/Core/ShadyportPortuguese.inl` · acabamento novo

Acrescenta, junto das outras cores das armas (perto de `{TEXT("Olive green"),...}`):
```cpp
{TEXT("Wood and steel"),TEXT("Madeira e aço")},
```
Deixa `Olive green` ficar só se outro sítio o usar: hoje só a KA47 o usa. Se o `python Tests/languages.py` se queixar de entradas sem uso, retira-a. Corre esse teste no fim.

## 3. `Source/Shadyport/Gameplay/Equipment/ShadyportCadence.h` · cadência

Antes:
```cpp
    inline constexpr double VagaInterval=.146, NorteInterval=.070;
```
Depois:
```cpp
    inline constexpr double VagaInterval=.146, NorteInterval=.070, DunaInterval=.100; // KA47: automatic at 600 rpm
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
- O drift de .015 mantém a precisão em movimento que a KA47 já tinha. `ETrigger::Burst` e `BurstInterval` ficam no código (o `Character.cpp` usa-os de forma genérica), mas deixam de ter utilizador.
- **Equilíbrio, a decidir pelo Design de jogo:** com o dano de hoje (`{35,28,24,21}` em `ShadyportRules.h`), a cadência passa de cerca de 3,8 para 10 tiros por segundo, ou seja 2,6 vezes o DPS. Fica 46 % acima da MK4A (35 a cada 0,146 s). O jogador aprovou os 600 rpm, mas não reviu o dano. Mantive o dano e assinalo o risco.

## 5. `Source/Shadyport/Gameplay/ShadyportRules.h` · só o comentário

Antes: `{{35,28,24,21},100,200,.83},    // KA47 · burst rifle`
Depois: `{{35,28,24,21},100,200,.83},    // KA47 · automatic rifle (KA47, 600 rpm)`

## 6. `Source/Shadyport/Visuals/Characters/ShadyportViewArms.cpp` · pega da mão de apoio

Antes (com o valor da MK4A de agora):
```cpp
        static const FSupportGrip Grips[]={{33.3,20.,10.,0.,10.9,3.6,3.55,30.}};
        if (Design<0 || Design>=UE_ARRAY_COUNT(Grips)) return false;
```
Depois (a entrada da MK4A fica como ela a deixar; os índices 1 a 3 ficam vazios e não têm pega):
```cpp
        // MK4A and KA47 hold the handguard; an empty entry (A=0) leaves the support hand free.
        static const FSupportGrip Grips[]={{33.3,20.,10.,0.,10.9,3.6,3.55,30.},{},{},{},
            {31.,20.,10.,0.,5.52,3.01,1.98,30.}};
        if (Design<0 || Design>=UE_ARRAY_COUNT(Grips) || Grips[Design].A<=0) return false;
```
- O guarda-mão da KA47 vai de X 23,3 a 38,7. A secção em X 31 tem centro (0, 5,52) e meias medidas de 3,01 × 1,98 cm, no espaço da malha com a origem no pivot do punho.
- Yaw, Roll e Swing são os da MK4A. Afina-os ao vivo com `-SupportGrip="31 20 10 0 5.52 3.01 1.98 30"`.
- É uma mudança visível: a KA47 não tinha mão de apoio. Se ficar mal na TestZone, a entrada 4 sai e a mão esquerda fica livre, como antes.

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
- O `DetailScale` do modelo 4 (.55, .53, .53) fica como está. Valida cada acessório na TestZone.

## 9. `ShadyportViewHandling.h` e `ShadyportReloadView.cpp`

Não mudam. O perfil `{.1,1.1,4.2,8,12,2.3,4.4}` mantém-se: a arma tem quase o mesmo comprimento (−4 cm) e o mesmo peso visual. A recarga não tem casos especiais para o design 4. O sacar fica igual.

## 10. Compilação e validação (na minha vez)

- Live Coding numa janela já aberta (`LiveCoding.Compile`). Se não aceitar (a mudança de `constexpr` nas tabelas pode ser estrutural), usa o `Build.bat`.
- Na TestZone, com `Tools/Shadyport.ps1 Live -TestZone`, verifica:
  - o sacar igual;
  - a pega na primeira e na terceira pessoa, incluindo o antebraço na coronha e a mão esquerda no guarda-mão;
  - o modo automático a 600 rpm, com o som da tomada A com Fundição;
  - a recarga com o Direto 06 e o carregador a sair e a encaixar;
  - os acessórios;
  - o menu K (a KA47 aparece no slot da KA47 e gera-se);
  - o `python Tests/languages.py`.
- Fecha as instâncias que eu abrir. Não faço commits.
