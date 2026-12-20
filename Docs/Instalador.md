# Instalador e versões para os testers

`Shadyport-Setup.exe` é um ficheiro pequeno que cabe numa mensagem de Discord. Descarrega o jogo, cria os atalhos e fica como arranque do jogo. Cada vez que alguém abre o atalho Shadyport, procura uma versão nova, instala-a e abre o jogo. Só é preciso enviar o instalador uma vez a cada pessoa.

## Lançar uma versão

Estes passos respondem ao pedido «Lançar versão alpha tester». As condições para lançar estão no [AGENTS.md](../AGENTS.md#lançar-versão-alpha-tester).

### 1. Confirmar que pode sair

```powershell
git fetch origin
git status -sb
gh release list --repo johnnyzao/Shadyport-Alpha
```

A `main` tem de coincidir com `origin/main`, sem alterações por commitar em `Source/`, `Content/` ou `Config/`. O pacote usa o que está na pasta, por isso qualquer trabalho a meio iria parar aos testers.

Vê o que mudou desde o commit da versão anterior, com `git log`, e os erros por resolver no fórum `feedback` do Discord. Se nada do que mudou interessar aos testers, diz isso e não lances.

Escolhe o número a partir da última versão publicada. Sobe o último algarismo para correções e ajustes (0.4.1 → 0.4.2) e o do meio para novidades grandes (0.4.2 → 0.5.0). O jogo só deixa entrar na mesma sala quem tem o mesmo número.

### 2. Preparar e testar

```powershell
.\Tools\Installer\Release.ps1 -Version 0.4.2 -Notes 'O que mudou e o que testar.'
.\Tools\Shadyport.ps1 Test -Suite All
python -B Tests/TestZone.py --executable Builds/Shadyport/Windows/Shadyport/Binaries/Win64/Shadyport.exe
python -B Tests/instalador.py
```

O primeiro comando muda a versão em `Config/DefaultGame.ini`, empacota, testa uma sala Alpha-Tester com dois processos do jogo empacotado e prepara tudo em `Builds/Release/<versão>`. Nada sai deste PC. Os outros validam o mesmo pacote e o instalador. Junta os testes das áreas que mudaram.

A bateria pára na primeira falha e esconde o que vem a seguir. Se um ensaio falhar, repete-o. Se falhar outra vez, não lances. Se passar, conta a falha intermitente ao utilizador no passo 3.

As notas são para jogadores: duas ou três frases em português sobre o que mudou e o que experimentar, sem nomes de ficheiros nem termos técnicos.

A pasta da versão fica com o `Shadyport-Setup.exe`, o zip do jogo, o `latest.json` que o instalador consulta e o `discord.txt`.

### 3. Pedir o sim

Mostra ao utilizador a versão, as notas, os testes com o resultado de cada um, o que ficou por testar e o texto do Discord. Espera pelo sim.

### 4. Publicar

Faz o commit só de `Config/DefaultGame.ini`, com a mensagem `Versão alpha 0.4.2`, e envia-o para `origin/main`. Esse commit marca o código que os testers têm. Depois publica o pacote já testado, com a mesma versão e as mesmas notas.

```powershell
.\Tools\Installer\Release.ps1 -Version 0.4.2 -Notes 'O que mudou e o que testar.' -SkipPackage -Publish
```

Se a `main` ou o pacote tiverem mudado desde os testes, volta ao passo 1.

### 5. Confirmar como um tester

Descarrega o instalador pela [ligação pública](https://github.com/johnnyzao/Shadyport-Alpha/releases/latest/download/Shadyport-Setup.exe) para uma subpasta de `output/` e instala o jogo nessa pasta, sem tocar nos atalhos nem na cópia do utilizador.

```powershell
$teste="$PWD\output\versao-publicada"
New-Item -ItemType Directory $teste | Out-Null
Invoke-WebRequest https://github.com/johnnyzao/Shadyport-Alpha/releases/latest/download/Shadyport-Setup.exe -OutFile "$teste\Shadyport-Setup.exe" -UseBasicParsing
(Start-Process "$teste\Shadyport-Setup.exe" "--silent --no-register --dir `"$teste\jogo`"" -Wait -PassThru).ExitCode
Get-Content "$teste\jogo\version.txt"
```

O código tem de ser 0 e a versão a nova. Abre `jogo\Shadyport Launcher.exe --no-register`, confirma que o menu aparece e fecha só esse processo. No fim apaga a pasta de teste.

### 6. Avisar no Discord

Publica o `discord.txt` em [alpha-tester](https://discord.com/channels/1582787911298846973/1582795637068537987), no servidor Shadyport, com a menção `@🧪 Tester` no topo. Os testers estão todos nessa sala. Usa `anúncios`, que chama toda a gente, apenas se o utilizador o pedir. A mensagem fixada não muda, porque a ligação aponta sempre para a versão mais recente.

Faz isto pelo browser, com a sessão do utilizador. Se não estiver iniciada, pede-lhe que entre ou dá-lhe o texto para colar. Nunca uses o token da conta.

### Se a versão sair estragada

Avisa o utilizador e prepara o número seguinte. Se os testers não conseguirem jogar, propõe voltar à anterior enquanto não há correção:

```powershell
gh release edit v0.4.1 --repo johnnyzao/Shadyport-Alpha --latest
```

O instalador segue a versão marcada como mais recente, mesmo que tenha um número mais baixo.

## Onde ficam as versões

Num repositório público separado, por omissão `johnnyzao/Shadyport-Alpha`. Tem de ser público porque o instalador descarrega sem iniciar sessão. O endereço fica gravado no instalador. Se mudares de repositório, todos precisam de um instalador novo.

## O que o instalador faz

- Deixa escolher a pasta. Por omissão usa `%LOCALAPPDATA%\Programs\Shadyport` e não pede permissões de administrador. Se a pasta escolhida já tiver outros ficheiros, cria lá dentro uma pasta `Shadyport`.
- Continua uma transferência interrompida e confirma o SHA-256 antes de instalar.
- Mantém a versão anterior até a nova estar pronta. As definições e o progresso passam para a nova versão.
- Sem Internet, deixa abrir a versão instalada.
- Remove-se em **Definições do Windows → Aplicações**. Apaga o jogo, as definições e o progresso, depois de perguntar.

Cada atualização descarrega o jogo completo. Se dois jogadores tiverem versões diferentes, o jogo recusa a entrada e diz para atualizar os dois. A versão aparece no painel de sala da **TESTZONE** ao carregar em **F4**.

O instalador não tem assinatura digital, por isso o Windows pode mostrar o aviso do SmartScreen.

## Testar

`python -B Tests/instalador.py` instala, atualiza e remove um jogo falso com um servidor local. Não toca nos atalhos, no registo nem numa instalação existente. `Tests/AlphaNet.ps1 -Mismatch` confirma o aviso de versões diferentes.
