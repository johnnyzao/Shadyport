# Medkit

O gesto do jogo é o **Ombro** (`Shadyport.Medkit 2`, `Content/Shadyport/Motion/KitOmbro.bin`), com o [banco de som PlacaKit](../../Partilhados/Audio/PlacaKit/README.md) e a [transição de arma de referência](../../../Docs/Regras/Animacao.md#transição-obrigatória-entre-a-arma-e-a-animação). O resto desta página descreve o estudo anterior.

## 01 Costelas

A alternativa B aplica a parte superior do corpo sobre a locomoção e prende o estojo à mão esquerda e a compressa à direita. A dobradiça segue a caixa. O invólucro acompanha a compressa até à mordida. O relógio replicado de consumo dá a fase nas duas durações. O código de apresentação deixa as mãos livres durante o disparo e oculta as peças quando o gesto é interrompido.

## Comparar na TestZone

Na raiz, com o editor Development compilado, abre a TestZone e usa o script em PowerShell.

```powershell
.\Tools\Shadyport.ps1 Live -TestZone
.\Tools\Atelier\Medkit.ps1 B
.\Tools\Atelier\Medkit.ps1 A
```

Sem argumento, o script alterna entre A e B. Com várias janelas Live, usa `-Port` para restringir a troca a uma delas. A variável de consola é `Shadyport.Medkit`, local a cada cliente. Para comparar a mesma versão em rede, ativa-a também no observador.

## Ensaios

```powershell
node Tools/Atelier/BakeMedicKit.cjs --check
python Tools/Testar.py -n 1 -- Tests/medkit.py output/medickit-parado --skin
python Tools/Testar.py -n 1 -- Tests/medkit.py output/medickit-corrida --speed 560 --skin
python Tools/Testar.py -n 1 -- Tests/medkit.py output/medickit-sprint --speed 850 --heavy --skin
```

Usa uma pasta nova por execução. O ensaio força o relógio na TestZone para capturar a pose, verificar a presença das quatro peças e a sua remoção, e medir a pele com `--skin`. Não exercita o inventário, a cura do servidor nem a replicação.

## Sincronização a rever

Os ficheiros Recorte09 originais iniciam a abertura aos 0,220 s. A tampa começa a rodar aos 0,730 s na cura normal e aos 0,803 s na longa. O primeiro som de tratamento precede a saída da gaze. Falta um som dedicado ao rasgão e a primeira pressão nas costelas ocorre em silêncio aos 2,610 ou 2,871 s. O encaixe final coincide com o som de fecho.

As fontes e os procedimentos de reprodução estão em [Movimento](Movimento/README.md) e [Aderecos](Aderecos/README.md).
