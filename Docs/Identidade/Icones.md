# Ícones internos do Shadyport · Bruma

**Família aprovada para a interface em Sal & Cobalto.** A mala, o Maré GT, o ferry, o farol e a bússola são a referência para os restantes ícones do jogo. Reutiliza estes SVG sempre que o mesmo motivo aparecer no [HUD Bruma](HUD.md), no mapa ou nos menus.

## Escolha do fundo

Os nomes das variantes indicam o fundo em que se leem melhor. Ambas usam os mesmos contornos.

- **Cobalto** é a variante por defeito. Usa Branco Sal (`#FFFFFF`) no traço e Ciano Sinal (`#4AD8E8`) nos pormenores de orientação. Sobre a carta ou sobre uma cena de luminosidade variável, coloca uma proteção escura por trás do glifo.
- **Sal** usa Cobalto Noite (`#0C1726`) sobre fundos claros. O pormenor de orientação escurece para `#2F8595`, uma mistura de 57% de Ciano Sinal com 43% de Cobalto Noite. A tinta mais escura mantém visíveis os pormenores pequenos sobre branco.

Consulta a [paleta oficial](Paleta-Sal-Cobalto.md) para os restantes estados da interface.

## Originais editáveis e ordem do atlas

| Índice | Motivo | Cobalto · fundo escuro | Sal · fundo claro | Origem em píxeis |
| --- | --- | --- | --- | --- |
| 0 | Mala | [SVG](../../Assets/Interface/HUD/BrumaIcons/Cobalto/mala.svg) | [SVG](../../Assets/Interface/HUD/BrumaIcons/Sal/mala.svg) | 0, 0 |
| 1 | Maré GT | [SVG](../../Assets/Interface/HUD/BrumaIcons/Cobalto/mare-gt.svg) | [SVG](../../Assets/Interface/HUD/BrumaIcons/Sal/mare-gt.svg) | 128, 0 |
| 2 | Ferry | [SVG](../../Assets/Interface/HUD/BrumaIcons/Cobalto/ferry.svg) | [SVG](../../Assets/Interface/HUD/BrumaIcons/Sal/ferry.svg) | 256, 0 |
| 3 | Farol | [SVG](../../Assets/Interface/HUD/BrumaIcons/Cobalto/farol.svg) | [SVG](../../Assets/Interface/HUD/BrumaIcons/Sal/farol.svg) | 384, 0 |
| 4 | Bússola | [SVG](../../Assets/Interface/HUD/BrumaIcons/Cobalto/bussola.svg) | [SVG](../../Assets/Interface/HUD/BrumaIcons/Sal/bussola.svg) | 0, 128 |

O [atlas transparente](../../Assets/Interface/HUD/BrumaIcons.png) contém a variante Cobalto em RGBA com 512 × 256 px. As células de 128 × 128 px distribuem-se por quatro colunas e duas linhas. As três últimas ficam livres. Conserva a ordem dos índices e a margem transparente original ao atualizar um desenho.

## Desenhar um motivo novo

1. Confirma se já existe um motivo com o mesmo significado. Parte da silhueta reconhecível do objeto no jogo.
2. Usa uma prancheta quadrada de 96 unidades, correspondente à grelha de 24 px. O traço principal tem 6,2 unidades, cerca de 1,55 px a 24 px. Mantém as terminações e junções arredondadas e o interior aberto.
3. Reserva o ciano para um pormenor que ajude a identificar o objeto, como o losango da mala ou a onda do ferry. A silhueta deve continuar reconhecível sem cor.
4. Guarda as duas variantes nas pastas respetivas e compara-as a 16, 24 e 32 px sobre fundo escuro, fundo claro e carta. Se o motivo entrar no atlas, acrescenta-o ao gerador sem mudar os índices existentes.

## Gerar e importar no Unreal 5.9

Na raiz do Shadyport, executa `node Tools/hud_bruma_icons.cjs`. O [gerador](../../Tools/hud_bruma_icons.cjs) usa Node.js e `@resvg/resvg-js` 2.6.2, a mesma instalação do provador em `.artifacts/bruma-provador`. Numa máquina nova, instala-a com `npm install --prefix .artifacts/bruma-provador --no-save @resvg/resvg-js@2.6.2`. Os SVG canónicos são suficientes para repetir a geração.

Com o caminho do UnrealEditor-Cmd.exe em `$editorCmd`, executa o [importador](../../Tools/import_hud.py) em PowerShell.

```powershell
& $editorCmd (Resolve-Path Shadyport.uproject).Path -run=pythonscript "-script=$((Resolve-Path Tools/import_hud.py).Path)" -BrumaIcons -NullRHI -NoLiveCoding -unattended
```

A opção `-BrumaIcons` importa apenas `/Game/Shadyport/Art/Barro/HUD/BrumaIcons.BrumaIcons`. A textura usa o grupo UI, compressão de ícones, sRGB, sem mipmaps e com streaming desativado.
