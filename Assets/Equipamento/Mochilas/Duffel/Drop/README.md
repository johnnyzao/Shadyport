# Duffel aberta · saque pessoal

Variante estática de [Duffel.blend](../Duffel.blend) (SHA-256 `C9293B3E444439A5413633C0E37DEF7DE777E6C8CAA55773AF59BA7A9552CD2E`). A origem do modelo Tripo fornecido pelo jogador está na [ficha da mochila](../README.md). O dinheiro é cenográfico. O conteúdo saqueável continua a ser o inventário perdido, mesmo quando não há dinheiro.

| Peça fixa | Origem e contacto | Material |
| --- | --- | --- |
| Corpo, bolsos, fechos laterais | Corpo nivelado, fundo em Z=0, corte superior curvo | M_Duffel e M_Duffel_Metal |
| Correia traseira | Strap_Display dobrada pelos pontos de suspensão | M_Duffel_Webbing e M_Duffel_Metal |
| Boca e fundo interior | Zip_Lining fechado com rebordo dobrado, Zip_Teeth ao longo do perímetro | M_Duffel_Inside e M_Duffel_Metal |
| 18 maços | Quatro pilhas de quatro e dois maços soltos por cima | M_CashStack do [Cash Stack oficial](../../../Dinheiro/Cash.glb) |

O Blender e o GLB contêm 18 instâncias da mesma malha. Os dois maços superiores mantêm as medidas originais. Os interiores usam 86% da largura e do comprimento para respeitar a curvatura do forro. O FBX reúne apenas as peças da mala, com pivô na base, comprimento em X e vertical em Z. No Unreal, o ator acrescenta as 18 instâncias de SM_CashStack com Nanite. A correia estendida conta para a largura total. A mala tem uma caixa de colisão simples. O ator mantém a colisão de movimento desativada e verifica o alcance e a visibilidade do saque.

## Reprodução a partir da raiz

```powershell
$d = 'Assets/Equipamento/Mochilas/Duffel/Drop'
blender -b --factory-startup --python-exit-code 1 -P "$d/drop.py"
python Tools/Testar.py -n 1 -- "$env:UE_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" "$PWD/Shadyport.uproject" -RenderOffscreen -unattended -nosplash -nop4 -NoSound -NoLiveCoding -NoAnalytics -ini:Engine:[SystemSettings]:r.Streaming.PoolSize=384 "-ExecutePythonScript=$PWD/$d/import_drop.py"
./Tools/Compilar.ps1
python Tools/Testar.py -n 2 -- Tests/DuffelDrop.ps1
```

O script requer o CashStack.blend oficial. A origem Cash.glb tem o mesmo SHA-256 do ficheiro fornecido pelo jogador, cash stack 3d model.glb. O importador usa o editor com renderização fora do ecrã para criar os LODs, tal como o da Duffel original. Reutiliza os três materiais existentes sem os regravar.

## Verificação

O FBX reaberto no Blender 4.5.15 tem 13 828 triângulos. O Unreal 5.9 Development importou a mala com 13 815, 6907, 3453 e 1382 triângulos nos quatro LODs, quatro materiais e uma caixa de colisão. A mala sem os maços mede 47,65 × 38,50 × 22,06 cm, com a base em Z=0. O forro novo e os dentes têm duas faces por aresta e orientação consistente. A pele exterior e as fitas originais são superfícies parciais, com forro separado.

A preview 3D foi aprovada no Chrome. A validação da morte e do saque em rede no Unreal está pendente.

O teste de rede usa uma sala local da TestZone. Para exercitar a regra de morte de quem tem base, ativa temporariamente essa condição só durante a chamada a Eliminate. Esvazia as provisões do observador para haver espaço e pede o acesso e a transferência pelos RPC do inventário. A sala Alpha normal continua a repor o kit. O teste não altera as regras da sala nem grava uma base.
