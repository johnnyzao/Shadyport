# Northwind · edições exatas para a integração (preparado a 18/12/2026, não aplicado)

> **Ultrapassado a 19/12/2026.** A integração foi feita com a malha original HD e outros valores. Ver «Integração no jogo» no [HANDOFF](HANDOFF.md).

Só aplicar quando o orquestrador der a vez (depois da Dune). Nada disto foi editado em `Source/` nem `Content/`.

## 1. `Source/Shadyport/Gameplay/Equipment/ShadyportEstaleiro.h` (linha 41)

Hoje:
```cpp
        {TEXT("Norte"),TEXT("Northwind"),TEXT("Petrol blue"),TEXT("mint"),.72f,.13f,19,{5,0,1},{-6,-2.9,6}},
```
Novo, **opção A: com os ficheiros aprovados** (o jogador tem de autorizar o uso de `Mesh`/`Shot`/`Dry`):
```cpp
        // Northwind: the pivot is the palm on the grip, so the model needs no centring offset.
        {TEXT("Norte"),TEXT("Northwind"),TEXT("Petrol blue"),TEXT("mint"),.72f,.13f,19,{0,0,0},{-1,-2.9,7},
            TEXT("/Game/Shadyport/Equipamento/Armas/Northwind/SM_Northwind"),
            TEXT("/Game/Shadyport/Equipamento/Armas/Northwind/Estaleiro_Northwind_Disparo"),1.f,
            TEXT("/Game/Shadyport/Equipamento/Armas/Northwind/Estaleiro_Northwind_Vazio")},
```
- `ShotGain` fica 1.f (a afinação 1.41 da Breaker não passa para aqui sem ordem do jogador).
- O acabamento «Petrol blue» mantém-se (o modelo novo é liga clara e preto; mudar o nome pede entrada pt-PT e `Tests/idiomas.py`, só com aprovação).

**Opção B: sem `Mesh`/`Shot`/`Dry`:** só `Centre {0,0,0}` e `Tag {-1,-2.9,7}`; o modelo novo então tem de entrar no caminho Estaleiro (`/Game/Shadyport/Estaleiro/SM_Norte`), o disparo continua Estalo e o vazio fica mudo.

## 2. Assets a importar (opção A)

| Origem | Destino `Content/` |
| --- | --- |
| `SM_Northwind.fbx` + `Textures/` (ligar à mão `T_Northwind_MetalRough.png`: R=AO?, G=roughness, B=metal, ver §2 do HANDOFF) | `/Game/Shadyport/Equipamento/Armas/Northwind/SM_Northwind` |
| Peças da recarga (`SM_Northwind_Parts.fbx`: corpo e carregador) com os sufixos que `ReloadPath()` usar — **confirmar os sufixos com a importação da Breaker/Dune** (`Tools/import_equipamento.py`) | `/Game/Shadyport/Equipamento/Armas/Northwind/SM_Northwind<sufixo>` |
| `Audio/disparo_ferrolho.wav` | `.../Northwind/Estaleiro_Northwind_Disparo` |
| `Audio/vazio_direto.wav` | `.../Northwind/Estaleiro_Northwind_Vazio` |

Verificar a correspondência amostra a amostra dos WAV importados. Recarga: Direto 06 `07-norte.wav`, já no jogo, sem mudanças. Não passar o modelo pelo `export_estaleiro.py`.

## 3. Recarga (valores do HANDOFF §3)

- `ShadyportReloadBake.cpp`, `Moving[5]`: `{-11.,-4.5,-19.,-8.,9.}` → `{-4.,6.,-17.,-6.,9.}` (só se a peça móvel continuar a sair por ilhas; com `Mesh` a recarga usa as peças separadas e este valor pode deixar de contar, confirmar no código no momento).
- `ShadyportReloadView.cpp`, `Pins[5]`: `{-4,2,8}` → `{1,2,9}`.
- `ShadyportReloadView.cpp`, pega de apoio da Norte: `(.3,-3.6,-4.5)` → `(.3,-4.0,-4.5)`.
- Sem mudanças: `NortePull`, `NorteReturnFrom`, fases, `ShadyportViewHandling.h`, sacar da arma.

## 4. Validação no Unreal (`Tools/Shadyport.ps1 Live -Patio`)

Menu de Administrador (`K`) gera a Northwind; mão direita no punho; carregador sai e volta sem atravessar o punho; mindinho vs topo do carregador (≤1,2 cm); mira em 1.ª pessoa (2,4 cm mais baixa); silenciador junto a paredes; rajada a 70 ms com o Ferrolho; vazio num gatilho novo sem munição; 3.ª pessoa em Lean e Slim.
