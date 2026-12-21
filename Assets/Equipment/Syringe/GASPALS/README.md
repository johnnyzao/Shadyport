# Syringe GASPALS · v6

Versão B aprovada do estudo da syringe. A referência A permanece em `Content/Shadyport/Motion/Caido/syringe.bin`. A exportação não altera a referência, a queda ou a pose de repouso.

## Reproduzir

Na raiz do Shadyport, com Node.js, Playwright, Chrome instalado e Python com NumPy, executa os comandos seguintes. O primeiro grava os dois binários. O segundo repete o cálculo em Chrome e compara todos os bytes sem escrever. O terceiro verifica ambos os punhos no esqueleto condutor.

```powershell
node Tools/Atelier/BakeSyringeGASPALS.cjs
node Tools/Atelier/BakeSyringeGASPALS.cjs --check
python Tests/syringe.py --ref Assets/Equipment/Syringe/GASPALS/thief.json
```

O exportador serve os ficheiros versionados ao Chrome em memória. Reutiliza Three.js, o carregador e `Ladrao.glb` de `.runtime/previews/gesto-11/`. Não requer a pasta de outputs, o Unreal nem um servidor externo.

## Fontes e camadas

- `base.bin` é a camada corporal GASP a 60 Hz. O gesto usa os primeiros 0,30 s de `M_ragdoll_getup_crouch_L` do Game Animation Sample, sobre a ação original. Para refazer apenas essa camada a partir do projeto Epic, usa `Tools/Atelier/SyringeGASPExport.py` no GASP e `python Tools/Atelier/BakeSyringeGASP.py --gasp <json-exportado> --ladrao Assets/Equipment/Syringe/GASPALS/thief.json`. A camada pronta está versionada.
- `thief.json` guarda a referência de SK_Ladrao. `Street_M.glb` é a malha do estudo usada para corrigir o apoio no chão, a posição dos dedos e o contacto da ponta na coxa.
- `hinge.json` contém as 241 chaves da v6 aprovada. São deltas de rotação de mundo XYZW em Three.js da clavícula, úmero, antebraço, mão e quatro ossos de torção direitos. A dobradiça é comum ao braço e ao antebraço. A pronação distribui-se pelos ossos de torção sem alterar o eixo do cotovelo.
- `pose.js` é o avaliador da v6, sem o visor. Sobre a base, aplica o apoio esquerdo de A, a camada do braço direito e os dedos relativos à mão. Resolve a oposição do polegar com curso de 1,1 cm e a profundidade da syringe na superfície da coxa. A elevação do corpo por contacto no chão entra e sai ao longo de seis fotogramas para ligar a `caido.bin`. Nos dois extremos usa os valores de repouso do jogo.

## Saída e validação

`syringe_gasp.bin` usa ERGB v2, 88 ossos locais, 241 poses de 0 a 4 s e seis alturas de contacto em cm, pela ordem de `BakeDowned.cjs`. `syringe_gasp_grip.bin` é uma sequência de 241 transformações relativas a `hand_r` do condutor. Cada uma tem sete float32 little-endian, posição XYZ em cm e rotação XYZW. A agulha aponta em +X. O modelo aparece entre os fotogramas 45 e 194. A pressão decorre de 112 a 139 com interpolação smoothstep.

O exportador mede a flexão do cotovelo, o desvio entre os dois eixos da dobradiça e a rotação do antebraço entre poses. Na v6, os máximos na malha de rua foram 125,38°, 0,0012° e 11,19° por fotograma. Nos punhos do condutor, `Tests/syringe.py` passou nos dois lados. O verificador da preview sinalizou uma aproximação braço–tronco superior à tolerância em 59 poses, até 1,67 cm, com o tronco estimado por secções elípticas. Esta medição do estudo não substitui a avaliação da malha final no jogo.

## Reprodução no Unreal

A v6 é a predefinição. Com uma sessão Live aberta, usa `Tools/Atelier/Syringe.ps1 Original` para A e `Tools/Atelier/Syringe.ps1 GASPALS` para B. A variável local `Shadyport.Syringe` aceita 0 e 1. Para comparar em rede, os dois clientes devem usar a mesma variante. Se faltar o clipe ou a pista da pega, o jogo usa A.

O modelo montado mantém-se disponível para A. Em B, `SM_SyringeBarrel` e `SM_SyringePlunger` partilham a origem do FBX e os materiais originais. A escala de 13/13,56 reproduz o comprimento da preview. A haste avança 11 mm no eixo da agulha. Para regenerar as peças usa `SyringePartes.py` no Blender e `SyringePartesImport.py` no Unreal através da fila do projeto.

Na TestZone, `-ShadyportDownPoseTest -DownSyringeOnly -UseFixedTimeStep -FPS=60 -PoseDrawn -DownExit` aceita `-DownShots=<pasta>` e `-DownSkin=<pasta>`. Usa uma pasta nova por corpo e por variante. Para medir tempos, substitui os argumentos de passo fixo, capturas e pele por `-DownPerf`. O ensaio de rede usa `-ShadyportGestureNet -DownSyringeNet` com GestureA e GestureB. O teste de regras `-ShadyportDownTest` começa sem o kit inicial.

A amostra Development de 20 de dezembro incluiu 240 poses renderizadas por execução, com 150 poses de syringe visível em Slim e Lean masculinos. A mão manteve contacto com as duas peças. O verificador da pele assinalou aproximações acima de 1,2 cm entre cabeça e tronco (até 4,8 cm), entre as mãos no regresso (3,1 cm), entre braço e tronco no Lean (2,3 cm), entre bacia e braço no Lean (1,4 cm) e entre bacia e mochila no Slim (3,7 cm). As matrizes da malha visível também deram máximos de 104,1° na prono-supinação junto ao repouso e 21,4° na inclinação lateral do tornozelo direito. A validação anatómica global continua pendente.
