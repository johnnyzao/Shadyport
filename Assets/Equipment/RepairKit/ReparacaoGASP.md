# RepairKit · reparação aprovada

A variante combina o movimento da anca de `M_Neutral_Stand_Idle_Loop` e
`M_Neutral_Crouch_Idle_Loop` do Game Animation Sample (Epic Games, licença de
conteúdo do Fab) com os cinco apertos de `Anim_RepararCarro_ClayGraph.usda`.
O GASP não fornece uma tomada de mecânico. O banco `LocomocaoGASP.bin` é o
do estudo de locomoção. Ativar o gesto mantém a marcha e o porte da arma.

O gesto acompanha a fase replicada do estojo. Durante seis segundos a
personagem acompanha a abertura do capô, apoia a esquerda, muda a chave de
ponto entre 3,1 e 3,6 s e testa a peça antes de se erguer. A penalização da
Mareta estende o gesto para 6,5 s. As mãos usam alvos relativos aos ombros.
O jogador tem de se colocar de frente para o motor. Não há encaixe específico
para cada veículo.

## Comparação e teste

Em desenvolvimento, `Tools/Atelier/Reparar.ps1 GASP` seleciona o estudo e
`Tools/Atelier/Reparar.ps1 Original` seleciona o gesto antigo. Usar `-Port` para
escolher uma única sessão Live. A opção de arranque `-RepairGASP` força a base GASP.

Na TestZone, usar `-ShadyportPoseMotionTest -PoseRepair -PoseRepairCar -RepairGASP -UseFixedTimeStep -FPS=60`
com `-PoseSkin=<pasta>` e `-PoseShots=<pasta>` em output. O teste força o gesto
e o capô do Maré GT, sem consumir inventário. Verificar os 360 fotogramas com
`Tests/amplitudes.py` e `Tests/pele.py`. A correção da postura em repouso acompanha a mistura do gesto. O solver dos braços permanece ativo até as mãos se afastarem das coxas e volta a atuar na saída. A correção do pescoço também se aplica em repouso com a variante ligada. A versão por camadas com o pulso corrigido foi aprovada e é a predefinição.


## Pega e som da chave de fendas

Nas duas variantes, o eixo do cabo segue os nós dos dedos e fica do lado
interno dos dedos fechados. A ferramenta só aparece depois de a mão fechar.
Correr também `python Tests/screwdriver.py <pasta>` sobre a exportação do
Unreal. O teste verifica a posição do cabo em relação à palma, o fecho do
dedo médio e a orientação da haste. Uma distância mínima nula entre mão e
ferramenta, por si só, também ocorre quando o cabo atravessa a palma.

Os cinco apertos começam aos 0,96, 1,45, 3,00, 3,92 e 4,88 s. A Mareta
mantém as fases relativas na versão de 6,5 s. O banco `Screwdriver` tem três
tomadas por duração, sintetizadas localmente por `Tools/Audio/render_screwdriver.py`.
Os originais estão em `Assets/Partilhados/Audio/Screwdriver/` e os pacotes
em `Content/Shadyport/Audio/Screwdriver/`. O som do capô é independente.

## Reparação por camadas · aprovada

Adaptação nativa do princípio de sobreposição do [GASPALS](https://github.com/PolygonHive/GASPALS)
ao solver do Shadyport em UE 5.9. Não importa o projeto da PolygonHive.
A sessão de locomoção mantém o porte e a infraestrutura comum. Aqui a mistura
é exclusiva da RepairKit em pé, por cima da base GASP. As curvas do olhar, tronco,
apoio esquerdo e mão da ferramenta são independentes. O apoio é definido no
espaço da personagem antes do IK e a transferência da chave começa depois
do terceiro aperto. A altura usa o eixo do capô com correção limitada a
âˆ’2/+7 cm. O jogador ainda precisa de estar de frente para o motor.
O ajuste é aproximado e não garante o encaixe em todos os modelos.

Na sessão Live usar `Tools/Atelier/Reparar.ps1 GASPALS -Port 18594` e
`Tools/Atelier/Reparar.ps1 GASP -Port 18594` para comparar. Para o teste
automatizado usar as camadas predefinidas e, na referência, `-ExecCmds="Shadyport.RepairLayers 0"`. Comparar duas
exportações com `python Tests/repair_layers.py <gasp> <camadas>`.
No Maré GT, TestZone a 60 Hz, a separação máxima do pulso esquerdo no apoio
passou de 9,10 a 0,00 cm em espaço da malha. No direito passou de 21,63 a
5,74 cm e de 15,85 a 4,86 cm nos dois intervalos medidos. A medição do
pulso não mede contacto da ponta da chave com o motor.

### Pulso direito

O gesto reparte a rotação axial pelos dois ossos de torção do antebraço
direito e limita a dobra residual a 16° com a pega completa. Para inspecionar
o lado da ferramenta, acrescentar `-PoseRepairWrist -StreetPick -StreetSex=1 -StreetBody=1`
ao teste com capturas. Correr `python Tests/repair_wrist.py <pasta>` além dos
testes de pele, amplitudes e chave. No corpo 1 do modelo feminino, a maior
diferença de rotação entre o último osso de torção e a mão durante o trabalho
passou de 45,16° para 19,43°. Esta medição inclui a flexão e a torção.
